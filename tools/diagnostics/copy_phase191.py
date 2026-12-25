"""Optional one-shot copy of the mod's own local diagnostic section.

For a later, separately authorized private test only. Run on the same PC
after the study, with the game still open. This reads only the named section
published by the Testing adapter. No process handle, injection or game input.
"""
import argparse
import ctypes
from ctypes import wintypes as win
import os
from pathlib import Path

from read_phase191 import SIZE, HEADER, decode, header
from phase_records191 import check, uint


def copy(pid, target):
    check(os.name == 'nt' and uint(pid, 1, 2**32 - 1), 'Windows session and PID required')
    api = ctypes.WinDLL('kernel32', use_last_error=True)
    api.OpenFileMappingW.argtypes = win.DWORD, win.BOOL, win.LPCWSTR
    api.OpenFileMappingW.restype = win.HANDLE
    api.MapViewOfFile.argtypes = win.HANDLE, win.DWORD, win.DWORD, win.DWORD, ctypes.c_size_t
    api.MapViewOfFile.restype = ctypes.c_void_p
    api.UnmapViewOfFile.argtypes = ctypes.c_void_p,
    api.CloseHandle.argtypes = win.HANDLE,
    name = 'Local\\Shogun2Testing191-' + str(pid)
    handle = api.OpenFileMappingW(4, False, name)  # FILE_MAP_READ
    if not handle:
        raise ctypes.WinError(ctypes.get_last_error())
    try:
        view = api.MapViewOfFile(handle, 4, 0, 0, SIZE)
        if not view:
            raise ctypes.WinError(ctypes.get_last_error())
        try:
            for _ in range(8):
                before = ctypes.string_at(view, HEADER.size)
                raw = ctypes.string_at(view, SIZE)
                if before == raw[:HEADER.size] == ctypes.string_at(view, HEADER.size):
                    check(header(before)['pid'] == pid, 'section owner mismatch')
                    break
            else:
                raise ValueError('busy observer. Try again after measured activity stops')
        finally:
            api.UnmapViewOfFile(view)
    finally:
        api.CloseHandle(handle)
    info, _, _ = decode(raw)
    with Path(target).open('xb') as f:
        f.write(raw)
    return info


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('pid', type=int)
    parser.add_argument('destination', type=Path, help='New private file outside the source tree')
    args = parser.parse_args()
    try:
        info = copy(args.pid, args.destination)
    except (OSError, ValueError) as error:
        parser.error(str(error))
    print('Inputs', info['input_count'], 'stage records', info['stage_count'],
          'overruns', info['overruns'], 'faults', info['faults'])
    return int(bool(info['overruns'] or info['faults']))


if __name__ == '__main__':
    raise SystemExit(main())
