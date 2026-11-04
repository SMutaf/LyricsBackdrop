# Third-party notices

This application is its own work, with two exceptions listed here. Both are
distributed under the MIT License, whose full text is reproduced below each
entry, together with the copyright line the work carries.

Qt itself is used under the LGPL and is linked dynamically; it is not
redistributed as part of this source tree and is not listed here.

---

## Simplex noise for GLSL

**Used in:** `src/view/shaders/ring.vert`, the particle ring's vertex
shader, where it sits inline above `main`.

**What was taken:** the three-dimensional simplex noise function and the
permutation helpers it is built from. The code was adapted rather than
copied verbatim — it is reformatted to this project's style and reduced to
the one function needed — but it is the same algorithm and the same
arithmetic, so it is credited as taken.

**Upstream:** `webgl-noise`, by Ian McEwan (Ashima Arts) and Stefan
Gustavson.

```
Copyright (C) 2011 Ashima Arts. All rights reserved.
Copyright (C) 2011 Stefan Gustavson. All rights reserved.

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
```

---

## Interactive Particles Music Visualizer

**Used in:** nothing, directly. No line of its code is in this tree.

**What was taken:** the approach. Reading it is what settled how the
particle ring is built — that the particles are laid out once and displaced
by noise in the vertex shader every frame, with nothing kept between frames,
rather than advanced through a pair of render targets; and that a handful of
audio bands driving a handful of uniforms is enough to make a ring answer
music.

It is listed because that is what was studied, and because being open about
where an idea came from costs nothing. Its licence is reproduced for the same
reason.

**Upstream:** a Codrops demo accompanying their article on the technique.

```
Copyright (c) 2009-2022 Codrops

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
```
