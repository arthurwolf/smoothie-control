#!/usr/bin/env python3
"""Serve a previously built Jekyll site on loopback; never invokes a builder."""
from functools import partial
from http.server import SimpleHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
import argparse

class ManualHandler(SimpleHTTPRequestHandler):
 def end_headers(self):
  # The only cross-origin consumer is the user's local panel package loader.
  if self.headers.get('Origin') == 'http://127.0.0.1:18474':
   self.send_header('Access-Control-Allow-Origin', 'http://127.0.0.1:18474')
  self.send_header('Vary', 'Origin')
  self.send_header('X-Content-Type-Options', 'nosniff')
  super().end_headers()
 def list_directory(self, path):
  self.send_error(404, 'Choose a documented page or package file')
  return None

def main():
 parser=argparse.ArgumentParser(description=__doc__)
 parser.add_argument('--directory',required=True,type=Path)
 parser.add_argument('--port',type=int,default=4328)
 args=parser.parse_args()
 directory=args.directory.resolve()
 if not (directory/'index.html').is_file():
  parser.error('The qualified Jekyll output is missing index.html; build remotely first.')
 if not 1024<=args.port<=65535:
  parser.error('Choose a user TCP port from 1024 through 65535.')
 server=ThreadingHTTPServer(('127.0.0.1',args.port),partial(ManualHandler,directory=str(directory)))
 try:
  server.serve_forever()
 except KeyboardInterrupt:
  pass
 finally:
  server.server_close()
if __name__=='__main__':
 main()
