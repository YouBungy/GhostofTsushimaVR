"""Read HWP1/HWP3 observation identity; never infer an eye for unknown phase."""
import argparse
import json
from pathlib import Path
import struct


def decode(data):
    if len(data) < 20:
        raise ValueError('truncated probe header')
    magic, count, stride, capacity, size = struct.unpack_from('<5I', data)
    if magic not in (0x48575031, 0x48575033) or count > 96 or capacity != 32 or size != 512:
        raise ValueError('unknown probe format or bounds')
    old_stride = 40 + capacity * (24 + size)
    if stride != old_stride + (24 if magic == 0x48575033 else 0) or len(data) != 20 + count * stride:
        raise ValueError('record size mismatch')
    rows = []
    for i in range(count):
        offset = 20 + i * stride
        key, obj, binding, render_pass, frame, blocks, renderer = struct.unpack_from('<3Q4I', data, offset)
        if blocks > capacity:
            raise ValueError('bad block count')
        row = dict(key=hex(key), object=hex(obj), binding=hex(binding), render_pass=render_pass,
                   virtual_frame=frame, blocks=blocks, renderer_rva=hex(renderer))
        if magic == 0x48575033:
            context, view, native_frame, phase = struct.unpack_from('<2QIi', data, offset + old_stride)
            row.update(context=hex(context), view=hex(view), native_frame=native_frame,
                       observed_pair_phase=phase)
        else:
            row.update(context=None, view=None, native_frame=None, observed_pair_phase=None)
        rows.append(row)
    return dict(version='HWP3' if magic == 0x48575033 else 'HWP1', saturated=count == 96, records=rows)


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('capture', type=Path)
    args = parser.parse_args()
    print(json.dumps(decode(args.capture.read_bytes()), indent=2))
