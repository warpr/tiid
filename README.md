tiid
====

[tiid](https://github.com/warpr/tiid) is my pebble watch face.

setup
-----

```sh
# The Pebble SDK doesn't currently support python 3.14 or newer
uv venv --python 3.13
uv python pin 3.13

# Install the "pebble" command, and use it to install the SDK
uv pip install pebble-tool
.venv/bin/pebble sdk install latest

# A C compiler for the desktop tests (bin/test), so Xcode isn't needed
uv pip install ziglang

```

License
=======

Copyright 2024 Kuno Woudt <kuno@frob.nl>

This program is free software: you can redistribute it and/or modify it under the
terms of the GNU Affero General Public License as published by the Free Software
Foundation, either version 3 of the License, or (at your option) any later version.

See [LICENSE.md](LICENSE.md).

SPDX-License-Identifier: AGPL-3.0-or-later
