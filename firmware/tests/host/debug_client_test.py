import importlib.util
from pathlib import Path
import unittest
import base64
import os
import pty
import select
import threading
spec=importlib.util.spec_from_file_location('debug_client',Path(__file__).parents[2]/'tools/debug_client.py')
module=importlib.util.module_from_spec(spec)
spec.loader.exec_module(module)
class ClientTests(unittest.TestCase):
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
 def test_serial_bmp_transfer(self):
  master,slave=pty.openpty();client=module.Client(os.ttyname(slave),timeout=2)
  expected=module.bitmap(40,20,bytes.fromhex('f800')*800)
  failures=[]
  def serve():
   try:
    pending=b''
    for _ in range(5):
     while b'\n' not in pending:
      if not select.select([master],[],[],3)[0]:raise RuntimeError('client request missing')
      pending+=os.read(master,1024)
     line,_,pending=pending.partition(b'\n')
     self.assertEqual(line[:1],b'\x02')
     request,command=line[1:].decode().split(' ',1)
     if command=='hello':payload='1 input=0'
     elif command=='snapshot':payload='1 40 20'
     else:
      offset=int(command.split()[2]);count=int(command.split()[3])
      self.assertEqual(count,min(module.BMP_CHUNK_BYTES,len(expected)-offset))
      payload=base64.b64encode(expected[offset:offset+count]).decode()
     response=f'boot noise\nSCDBG1 0 OK ignored\nSCDBG1 {request} OK {payload}\n'.encode()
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
     self.assertEqual(command,expected);seen.append(int(request))
     payload=' 1 input=0' if command=='hello' else ''
     os.write(master,f'SCDBG1 {request} OK{payload}\n'.encode())
   except BaseException as error:failures.append(error)
  thread=threading.Thread(target=serve);thread.start();output=io.StringIO()
  try:
   with patch.object(module.sys,'argv',['debug_client','--port',port,'sequence',*commands[1:]]),redirect_stdout(output):module.main()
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
 def test_bitmap(self):
  bmp=module.bitmap(2,1,bytes.fromhex('f80007e0'))
  self.assertEqual(bmp[:2],b'BM')
  self.assertEqual(bmp[54:],bytes([0,0,255,0,255,0,0,0]))
 def test_invalid_bitmap(self):
  with self.assertRaises(ValueError):module.bitmap(2,2,b'')
 def test_parse(self):
  self.assertEqual(module.parse_reply(b'SCDBG1 123 OK 1 2 3\n',123),'1 2 3')
  self.assertIsNone(module.parse_reply(b'boot log\n',123))
  self.assertIsNone(module.parse_reply(b'SCDBG1 122 OK\n',123))
  with self.assertRaises(RuntimeError):module.parse_reply(b'SCDBG1 123 ERR busy\n',123)
if __name__=='__main__':unittest.main()
