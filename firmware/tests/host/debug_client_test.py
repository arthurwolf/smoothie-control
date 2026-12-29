import importlib.util
from pathlib import Path
import unittest
import base64
import os
import pty
import select
import threading
import termios
spec=importlib.util.spec_from_file_location('debug_client',Path(__file__).parents[2]/'tools/debug_client.py')
module=importlib.util.module_from_spec(spec)
spec.loader.exec_module(module)
class ClientTests(unittest.TestCase):
 def test_serial_baud_and_restore(self):
  for baud,expected in ((115200,termios.B115200),(460800,termios.B460800)):
   with self.subTest(baud=baud):
    master,slave=pty.openpty();original=termios.tcgetattr(slave)
    try:
     client=module.Client(os.ttyname(slave),2,baudrate=baud) if baud==460800 else module.Client(os.ttyname(slave),2)
     try:self.assertEqual(termios.tcgetattr(slave)[4:6],[expected,expected])
     finally:client.close()
     self.assertEqual(termios.tcgetattr(slave),original)
    finally:os.close(master);os.close(slave)
 def test_invalid_baud_rejected_before_open(self):
  for baud in (0,9600,230400,921600,True,460800.0,'460800'):
   with self.subTest(baud=baud),self.assertRaisesRegex(ValueError,'baud'):
    module.Client('/nonexistent/invalid-baud-must-not-open',2,baudrate=baud)
 def test_button_helper_release_and_cancel(self):
  from unittest.mock import patch
  client=module.Client.__new__(module.Client);commands=[]
  client.request=lambda command:commands.append(command) or ''
  with patch.object(module.time,'sleep'):
   client.press_button('both',100)
  self.assertEqual(commands,['enable 1','input button-down boot','input button-down pwr','input button-up boot','input button-up pwr','enable 0'])
  commands.clear()
  def fail(command):
   commands.append(command)
   if command=='input button-down boot':raise RuntimeError('uncertain')
   return ''
  client.request=fail
  with patch.object(module.time,'sleep'),self.assertRaisesRegex(RuntimeError,'uncertain'):
   client.press_button('boot')
  self.assertEqual(commands,['enable 1','input button-down boot','enable 0'])
  for name,hold in [('other',100),('boot',0),('pwr',5001)]:
   with self.assertRaises(ValueError):client.press_button(name,hold)
 def test_socket_close_is_idempotent(self):
  read_fd,write_fd=os.pipe()
  client=module.Client.__new__(module.Client);client.is_socket=True;client.fd=read_fd;client.closed=False
  try:
   client.close()
   # Cleanup after a failed reconnect must preserve the reconnect error.
   client.close()
  finally:os.close(write_fd)
 def test_close_disconnected_device(self):
  master,slave=pty.openpty();client=module.Client(os.ttyname(slave),timeout=2)
  os.close(master)
  try:
   client.close()
   with self.assertRaises(OSError):os.fstat(client.fd)
  finally:os.close(slave)
 def test_reply_after_unterminated_boot_log(self):
  line=b'I (817) esp_image: segment sizeSCDBG1 17 OK 1 input=0\n'
  self.assertEqual(module.parse_reply(line,17),'1 input=0')
  self.assertIsNone(module.parse_reply(line,18))
  self.assertEqual(module.parse_reply(b'bootSCDBG1 17 OK payload SCDBG1 17 OK again\n',17),'payload SCDBG1 17 OK again')
  with self.assertRaisesRegex(RuntimeError,'busy'):module.parse_reply(b'bootSCDBG1 17 ERR busy\n',17)
 def test_serial_bmp_transfer(self):
  master,slave=pty.openpty();client=module.Client(os.ttyname(slave),timeout=2)
  expected=module.bitmap(40,20,bytes.fromhex('f800')*800)
  failures=[]
  def serve():
   try:
    pending=b''
    for _ in range(6):
     while b'\n' not in pending:
      if not select.select([master],[],[],3)[0]:raise RuntimeError('client request missing')
      pending+=os.read(master,1024)
     line,_,pending=pending.partition(b'\n')
     self.assertEqual(line[:1],b'\x02')
     request,command=line[1:].decode().split(' ',1)
     if command=='capture 1':
      os.write(master,f'SCDBG1 {request} ERR unsupported\n'.encode());continue
     if command=='hello':payload='1 input=0'
     elif command=='snapshot':payload='1 40 20'
     else:
      offset=int(command.split()[2]);count=int(command.split()[3])
      self.assertEqual(count,min(module.BMP_CHUNK_BYTES,len(expected)-offset))
      payload=base64.b64encode(expected[offset:offset+count]).decode()
     response=f'boot noise\nSCDBG1 0 OK ignored\nunfinished boot textSCDBG1 {request} OK {payload}\n'.encode()
     os.write(master,response[:7]);os.write(master,response[7:])
   except BaseException as error:failures.append(error)
  thread=threading.Thread(target=serve);thread.start()
  try:
   self.assertEqual(client.request('hello'),'1 input=0')
   self.assertEqual(module.capture_bmp(client),expected)
  finally:
   client.close();thread.join(4);os.close(master);os.close(slave)
  self.assertFalse(thread.is_alive())
  if failures:raise failures[0]
 def test_large_screenshot_can_complete_over_slow_serial(self):
  from unittest.mock import patch
  expected=module.bitmap(800,480,bytes.fromhex('0000')*(800*480))
  now=[1000.0]
  class SlowSerial:
   def request(self,command,deadline=None):
    if now[0]>=deadline:raise TimeoutError('transfer deadline exceeded')
    if command=='capture 1':raise RuntimeError('unsupported')
    if command=='snapshot':return '1 800 480'
    _,generation,offset,count=command.split();self_test.assertEqual(generation,'1')
    offset,count=int(offset),int(count);now[0]+=.4
    return base64.b64encode(expected[offset:offset+count]).decode()
  self_test=self
  with patch.object(module.time,'monotonic',side_effect=lambda:now[0]):
   self.assertEqual(module.capture_bmp(SlowSerial()),expected)
  self.assertGreater(now[0]-1000,180)
 def test_capture_lease_released_after_transfer_failure(self):
  calls=[]
  class Leased:
   def request(self,command,deadline=None):
    calls.append(command)
    if command=='capture 1':return ''
    if command=='snapshot':return '1 2 2'
    if command=='capture 0':return ''
    raise TimeoutError('lost BMP reply')
  with self.assertRaisesRegex(TimeoutError,'lost BMP reply'):module.capture_bmp(Leased())
  self.assertEqual(calls[0],'capture 1');self.assertEqual(calls[-1],'capture 0')
 def test_uncertain_capture_acquire_still_releases(self):
  calls=[]
  class Uncertain:
   def request(self,command,deadline=None):
    calls.append(command)
    if command=='capture 1':raise TimeoutError('acquire uncertain')
    return ''
  with self.assertRaisesRegex(TimeoutError,'acquire uncertain'):module.capture_bmp(Uncertain())
  self.assertEqual(calls,['capture 1','capture 0'])
 def test_unsupported_lease_uses_legacy_capture(self):
  expected=module.bitmap(2,2,bytes.fromhex('f800')*4);calls=[]
  class Legacy:
   def request(self,command,deadline=None):
    calls.append(command)
    if command=='capture 1':raise RuntimeError('unsupported')
    if command=='snapshot':return '1 2 2'
    offset,count=map(int,command.split()[2:]);return base64.b64encode(expected[offset:offset+count]).decode()
  self.assertEqual(module.capture_bmp(Legacy()),expected)
  self.assertNotIn('capture 0',calls)
 def test_capture_unavailable_is_not_legacy_fallback(self):
  calls=[]
  class Unavailable:
   def request(self,command,deadline=None):
    calls.append(command)
    if command=='capture 1':raise RuntimeError('unavailable')
    return ''
  with self.assertRaisesRegex(RuntimeError,'unavailable'):module.capture_bmp(Unavailable())
  self.assertNotIn('snapshot',calls)
 def test_leased_capture_waits_for_complete_frame_and_releases(self):
  calls=[];snapshots=[0];expected=module.bitmap(2,2,bytes.fromhex('f800')*4)
  class Leased:
   def request(self,command,deadline=None):
    calls.append(command)
    if command in ('capture 1','capture 0'):return ''
    if command=='snapshot':
     snapshots[0]+=1
     if snapshots[0]==1:raise RuntimeError('not_ready')
     return '1 2 2'
    offset,count=map(int,command.split()[2:]);return base64.b64encode(expected[offset:offset+count]).decode()
  self.assertEqual(module.capture_bmp(Leased()),expected)
  self.assertEqual(snapshots[0],2);self.assertEqual(calls[-1],'capture 0')
 def test_release_failure_does_not_hide_transfer_failure(self):
  class Broken:
   def request(self,command,deadline=None):
    if command=='capture 1':return ''
    if command=='snapshot':return '1 2 2'
    if command=='capture 0':raise RuntimeError('release lost')
    raise TimeoutError('BMP lost')
  with self.assertRaisesRegex(TimeoutError,'BMP lost') as caught:module.capture_bmp(Broken())
  self.assertTrue(any('release lost' in note for note in caught.exception.__notes__))
 def test_release_failure_after_success_is_reported(self):
  expected=module.bitmap(2,2,bytes.fromhex('0000')*4)
  class BrokenRelease:
   def request(self,command,deadline=None):
    if command=='capture 1':return ''
    if command=='snapshot':return '1 2 2'
    if command=='capture 0':raise RuntimeError('release lost')
    offset,count=map(int,command.split()[2:]);return base64.b64encode(expected[offset:offset+count]).decode()
  with self.assertRaisesRegex(RuntimeError,'release lost'):module.capture_bmp(BrokenRelease())
 def test_request_respects_expired_operation_deadline(self):
  client=module.Client.__new__(module.Client);client.timeout=2;client.request_id=0;client.pending=bytearray()
  with self.assertRaisesRegex(TimeoutError,'write timeout'):
   client.request('hello',deadline=module.time.monotonic()-1)
 def test_screenshot_rejects_expired_transfer_deadline_before_snapshot(self):
  class Client:
   def request(self,command,deadline=None):raise AssertionError('expired screenshot must not request a snapshot')
  with self.assertRaisesRegex(TimeoutError,'deadline already expired'):
   module.capture_bmp(Client(),deadline=module.time.monotonic()-1)
 def test_sequence_one_serial_connection(self):
  self.sequence_serial_connection(115200)
 def test_sequence_explicit_faster_baud(self):
  self.sequence_serial_connection(460800)
 def sequence_serial_connection(self,baud):
  from unittest.mock import patch
  from contextlib import redirect_stdout
  import io,json
  master,slave=pty.openpty();port=os.ttyname(slave)
  commands=['hello','enable 1','input next','enable 0'];seen=[];failures=[]
  def serve():
   try:
    pending=b''
    for expected in commands:
     while b'\n' not in pending:
      if not select.select([master],[],[],3)[0]:raise RuntimeError('sequence request missing')
      pending+=os.read(master,1024)
     line,_,pending=pending.partition(b'\n')
     self.assertEqual(line[:1],b'\x02')
     request,command=line[1:].decode().split(' ',1)
     self.assertEqual(termios.tcgetattr(slave)[4:6],[termios.B460800]*2 if baud==460800 else [termios.B115200]*2)
     self.assertEqual(command,expected);seen.append(int(request))
     payload=' 1 input=0' if command=='hello' else ''
     os.write(master,f'SCDBG1 {request} OK{payload}\n'.encode())
   except BaseException as error:failures.append(error)
  thread=threading.Thread(target=serve);thread.start();output=io.StringIO()
  try:
   baud_args=['--baud',str(baud)] if baud==460800 else []
   with patch.object(module.sys,'argv',['debug_client','--port',port,*baud_args,'sequence',*commands[1:]]),redirect_stdout(output):module.main()
  finally:
   thread.join(4);os.close(master);os.close(slave)
  self.assertFalse(thread.is_alive())
  if failures:raise failures[0]
  self.assertEqual(seen,list(range(seen[0],seen[0]+4)))
  results=[json.loads(line) for line in output.getvalue().splitlines()]
  self.assertEqual([r['command'] for r in results],commands[1:])
  self.assertEqual([r['request_id'] for r in results],seen[1:])
 def test_sequence_stops_without_retry(self):
  from unittest.mock import patch
  from contextlib import redirect_stdout
  import io
  class FakeClient:
   request_id=10
   def __init__(self,*args):self.commands=[];self.closed=False
   def request(self,command):
    self.request_id+=1;self.commands.append(command)
    if command=='hello':return '1 input=0'
    if command=='input next':raise RuntimeError('busy')
    return ''
   def close(self):self.closed=True
  client=FakeClient()
  with patch.object(module,'Client',return_value=client),patch.object(module.sys,'argv',['debug_client','--port','unused','sequence','enable 1','input next','enable 0']),redirect_stdout(io.StringIO()):
   with self.assertRaisesRegex(RuntimeError,'request 13.*busy'):module.main()
  self.assertEqual(client.commands,['hello','enable 1','input next'])
  self.assertTrue(client.closed)
 def test_request_validation(self):
  client=module.Client.__new__(module.Client)
  for command in ['hello\r', 'hello\n', 'hello\t', 'hello\x02', 'caf\u00e9', 'x'*255]:
   client.request_id=0
   with self.assertRaises(ValueError):client.request(command)
 def test_request_maximum_payload(self):
  from unittest.mock import patch
  client=module.Client.__new__(module.Client);client.request_id=0;client.fd=123;client.timeout=1;client.pending=bytearray()
  sent=[]
  def write(fd, data):sent.append(data);return len(data)
  with patch.object(module.os,'write',side_effect=write),patch.object(module.os,'read',return_value=b'SCDBG1 1 OK\n'),patch.object(module.select,'select',return_value=([123],[123],[])):
   self.assertEqual(client.request('x'*254),'')
  self.assertEqual(len(sent[0]),258)
  self.assertEqual(sent[0][:3],b'\x021 ')
 def test_partial_writes_stale_and_split_replies(self):
  from unittest.mock import patch
  client=module.Client.__new__(module.Client);client.request_id=0;client.fd=123;client.timeout=1;client.pending=bytearray()
  sent=bytearray()
  def write(fd,data):
   sent.extend(data[:3])
   return min(3,len(data))
  chunks=[BlockingIOError(),b'boot\nSCDBG1 4 OK stale\nSCDB',b'G1 1 OK text\r\nnext']
  with patch.object(module.os,'write',side_effect=write),patch.object(module.os,'read',side_effect=chunks),patch.object(module.select,'select',return_value=([123],[123],[])):
   self.assertEqual(client.request('hello'),'text')
   self.assertEqual(client.pending,b'next')
   self.assertEqual(sent,b'\x021 hello\n')
 def test_zero_write_and_oversized_line_stop(self):
  from unittest.mock import patch
  client=module.Client.__new__(module.Client);client.request_id=0;client.fd=123;client.timeout=1;client.pending=bytearray()
  with patch.object(module.os,'write',return_value=0),patch.object(module.select,'select',return_value=([123],[123],[])):
   with self.assertRaises(ConnectionError):client.request('hello')
  with patch.object(module.os,'write',side_effect=lambda fd,data:len(data)),patch.object(module.os,'read',return_value=b'x'*2048),patch.object(module.select,'select',return_value=([123],[123],[])):
   with self.assertRaisesRegex(RuntimeError,'oversized response'):client.request('hello')
   self.assertEqual(len(client.pending),4096)
 def test_mismatched_screenshot_header_stops_before_second_chunk(self):
  calls=[]
  class Mismatch:
   def request(self,command,deadline=None):
    calls.append(command)
    if command.startswith('capture '):return ''
    if command=='snapshot':return '1 800 480'
    return base64.b64encode(b'BM'+bytes(module.BMP_CHUNK_BYTES-2)).decode()
  with self.assertRaisesRegex(RuntimeError,'invalid BMP header'):module.capture_bmp(Mismatch())
  self.assertEqual(calls,['capture 1','snapshot','bmp 1 0 1152','capture 0'])
 def test_bitmap(self):
  bmp=module.bitmap(2,1,bytes.fromhex('f80007e0'))
  self.assertEqual(bmp[:2],b'BM')
  self.assertEqual(bmp[54:],bytes([0,0,255,0,255,0,0,0]))
 def test_bitmap_all_rgb565_colors_and_row_padding(self):
  raw=b''.join(value.to_bytes(2,'big') for value in range(65536))
  bmp=module.bitmap(256,256,raw)
  expected=bytearray()
  for value in range(65536):
   r,g,b=value>>11,(value>>5)&63,value&31
   expected.extend(((b<<3)|(b>>2),(g<<2)|(g>>4),(r<<3)|(r>>2)))
  self.assertEqual(bmp[54:],expected)
  for width in range(1,5):
   row=b'\xff'*3*width+bytes((-3*width)%4)
   self.assertEqual(module.bitmap(width,2,b'\xff'*4*width)[54:],row*2)
 def test_invalid_bitmap(self):
  with self.assertRaises(ValueError):module.bitmap(2,2,b'')
 def test_parse(self):
  self.assertEqual(module.parse_reply(b'SCDBG1 123 OK 1 2 3\n',123),'1 2 3')
  self.assertIsNone(module.parse_reply(b'boot log\n',123))
  self.assertIsNone(module.parse_reply(b'SCDBG1 122 OK\n',123))
  with self.assertRaises(RuntimeError):module.parse_reply(b'SCDBG1 123 ERR busy\n',123)
if __name__=='__main__':unittest.main()
