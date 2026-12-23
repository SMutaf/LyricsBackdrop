# Writes src/artwork/cover_network.bin: the numbers of the network that enlarges a
# cover, from the file its authors publish, as half floats and with nothing else.
#
#   python tools/make_cover_network.py realesr-general-x4v3.pth
#
# The file is an asset of https://github.com/xinntao/Real-ESRGAN/releases/tag/v0.2.5.0
# (sha256 8dc7edb9ac80ccdc30c3a5dca6616509367f05fbc184ad95b731f05bece96292), under the
# BSD 3-Clause License. Needs torch and numpy. Run once; the application never does.
#
# What is written, little endian: "LWCN", the number of layers, then for each layer the
# channels it takes and gives as 32-bit numbers, its weights by [out][in][row][column], its
# biases and the slopes of its PReLU. The last layer has no PReLU, which is a slope of one.

import pathlib
import struct
import sys

import numpy as np
import torch

weights = torch.load(sys.argv[1], map_location="cpu", weights_only=True)["params"]
layers = [n for n in range(len(weights)) if f"body.{n}.weight" in weights and weights[f"body.{n}.weight"].dim() == 4]


def half(tensor):
    return tensor.numpy().astype("<f2").tobytes()


out = bytearray(b"LWCN") + struct.pack("<I", len(layers))
for n in layers:
    w = weights[f"body.{n}.weight"]
    slopes = weights.get(f"body.{n + 1}.weight")
    if slopes is None:
        slopes = torch.ones(w.shape[0])
    out += struct.pack("<II", w.shape[1], w.shape[0]) + half(w) + half(weights[f"body.{n}.bias"]) + half(slopes)

target = pathlib.Path(__file__).resolve().parent.parent / "src" / "artwork" / "cover_network.bin"
target.write_bytes(out)
print(f"{target}: {len(layers)} layers, {len(out)} bytes")
