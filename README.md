tiid
====

[tiid](https://github.com/warpr/tiid) is my pebble watch face.

It shows sleep duration, steps and six time zones.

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

Open-source, not open-contribution
----------------------------------

This project is open source but closed to contributions.

This project is not my day job, and the enjoyment I get out of this project is mainly
down to these two properties:

1. There are no deadlines, I can work on a feature as long as I want.
2. I can make completely unreasonable and stubborn technology choices.

Collaborating on features or accepting and maintaining third party patches would
compromise this.


AI usage
--------

Code and assets in this project may have been made with AI assistance.

If you prefer not to use vibe-coded software, please use something else.


License
=======

Copyright 2026 Kuno Woudt <kuno@frob.nl>

This program is free software: you can redistribute it and/or modify it under the
terms of the GNU Affero General Public License as published by the Free Software
Foundation, either version 3 of the License, or (at your option) any later version.

See [LICENSE.md](LICENSE.md).

SPDX-License-Identifier: AGPL-3.0-or-later
