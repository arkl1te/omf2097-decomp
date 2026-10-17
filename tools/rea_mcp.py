#!/usr/bin/env python3
"""Minimal stdio MCP client for `rea --mcp`, so one Ghidra session serves many calls."""
import json
import os
import subprocess


class Rea:
    def __init__(self):
        env = dict(os.environ)
        env.setdefault('GHIDRA_INSTALL_DIR', os.path.expanduser('~/.local/opt/ghidra_12.1.4_PUBLIC'))
        self.p = subprocess.Popen(['rea', '--mcp'], stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                                  env=env, text=True, bufsize=1)
        self.next_id = 0
        self.request('initialize', {'protocolVersion': '2025-06-18', 'capabilities': {},
                                    'clientInfo': {'name': 'omf-decompile', 'version': '1'}})
        self.notify('notifications/initialized')

    def notify(self, method, params=None):
        self.p.stdin.write(json.dumps({'jsonrpc': '2.0', 'method': method, 'params': params or {}}) + '\n')

    def request(self, method, params):
        self.next_id += 1
        rid = self.next_id
        self.p.stdin.write(json.dumps({'jsonrpc': '2.0', 'id': rid, 'method': method, 'params': params}) + '\n')
        while True:
            line = self.p.stdout.readline()
            if not line:
                raise RuntimeError('rea exited')
            msg = json.loads(line)
            if msg.get('id') == rid:
                if 'error' in msg:
                    raise RuntimeError(msg['error'])
                return msg['result']

    def tools(self):
        return self.request('tools/list', {})['tools']

    def call(self, name, **args):
        res = self.request('tools/call', {'name': name, 'arguments': args})
        if res.get('structuredContent') is not None:
            out = res['structuredContent']
        else:
            text = ''.join(c.get('text', '') for c in res.get('content', []))
            try:
                out = json.loads(text)
            except ValueError:
                out = text
        if res.get('isError'):
            raise RuntimeError(out)
        return out

    def close(self):
        self.p.stdin.close()
        self.p.wait(timeout=60)


if __name__ == '__main__':
    import sys
    r = Rea()
    for t in r.tools():
        if len(sys.argv) < 2 or any(k in t['name'] for k in sys.argv[1:]):
            print(t['name'], '::', json.dumps(t.get('inputSchema', {}).get('properties', {}))[:600])
    r.close()
