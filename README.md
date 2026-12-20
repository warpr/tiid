tiid
====

[tiid](https://github.com/warpr/tiid) is my watch face for the Pebble Round 2.

**Get it from the [Pebble app store](https://apps.repebble.com/f273edc3739b4ae1ae84f153).**

It's intended for folks who have friends, family or coworkers all around the world.
Six time zones are always visible around the edge, so you can see what time it is
around the world.

UTC is a supported time zone, just in case you are the kind of person who looks at
server logs all day.

<p>
  <img src="docs/screenshots/gabbro_light.png" width="260" alt="Light theme: six time zones around the edge, with the battery level, date, time and steps in the middle">
  <img src="docs/screenshots/gabbro_dark.png" width="260" alt="Dark theme: the same layout, with sleep instead of steps">
</p>

- **Battery and date:** the date includes the week number. The background turns red
  when the battery is at 15% or less and not charging.
- **Time:** always in 24-hour format. The seconds appear while the backlight is on.
- **Time zones:** six zones, ordered from west to east.
- **Day:** a light theme with today's steps.
- **Night:** a dark theme with how long you've slept.

You can choose the time zones, and when the night starts and ends, on the settings
page in the Pebble phone app.  For each time zone we display the hour, not minutes /
seconds, because those are the same as yours anyway.  This does mean India, or any other
time zone which has an offset which isn't a full number of hours, isn't supported (sorry!).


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

Privacy
-------

tiid reads your steps and sleep only to show them on your watch.  It doesn't collect or
share any data.  Your settings stay on your phone and watch.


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
