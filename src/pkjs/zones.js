// Works out what the band shows for the chosen places, using the phone's own time
// zone data. Has no Pebble dependencies, so it can be tested with Node.

var places = require('./places');

var MINUTE_MS = 60 * 1000;
var HOUR_MS = 60 * MINUTE_MS;

// The time zones shown until others are chosen. Each has its own dropdown on the
// settings page, saved under ZONE_1 to ZONE_6.
var DEFAULTS = [
  'America/Los_Angeles',
  'America/New_York',
  'UTC',
  'Europe/Madrid',
  'Asia/Dubai',
  'Asia/Seoul'
];

function settingKey(index) {
  return 'ZONE_' + (index + 1);
}

function findPlace(timeZone) {
  return places.filter(function(place) {
    return place[0] === timeZone;
  })[0];
}

// The offset from UTC in hours at `time`, in milliseconds since the epoch.
function offsetAt(timeZone, time) {
  var fields = {};
  new Intl.DateTimeFormat('en-US', {
    timeZone: timeZone,
    hourCycle: 'h23',
    year: 'numeric',
    month: 'numeric',
    day: 'numeric',
    hour: 'numeric',
    minute: 'numeric'
  }).formatToParts(new Date(time)).forEach(function(part) {
    fields[part.type] = Number(part.value);
  });
  var local = Date.UTC(fields.year, fields.month - 1, fields.day, fields.hour, fields.minute);
  return (local - Math.floor(time / MINUTE_MS) * MINUTE_MS) / HOUR_MS;
}

function readPlace(place, time) {
  var offset = offsetAt(place[0], time);
  var year = new Date(time).getUTCFullYear();
  var standard = Math.min(offsetAt(place[0], Date.UTC(year, 0, 1)),
                          offsetAt(place[0], Date.UTC(year, 6, 1)));
  return {
    label: offset > standard && place[3] ? place[3] : place[2],
    offset: offset
  };
}

// What to send to the watch: the label and offset of each zone, west to east, such as
// "PST-8 EST-5 UTC0 CET1 GST4 KST9". Zones with the same offset keep the order of the
// dropdowns. Returns null if it can't be worked out: in the emulator, which has no time
// zone data, or if a place is no longer on a whole-hour offset.
function zonesMessage(settings, time) {
  if (typeof Intl === 'undefined') {
    return null;
  }
  var zones = DEFAULTS.map(function(timeZone, index) {
    var zone = readPlace(findPlace(settings[settingKey(index)]) || findPlace(timeZone), time);
    zone.index = index;
    return zone;
  });
  if (zones.some(function(zone) { return zone.offset % 1 !== 0; })) {
    return null;
  }
  zones.sort(function(a, b) {
    return a.offset - b.offset || a.index - b.index;
  });
  return zones.map(function(zone) {
    return zone.label + zone.offset;
  }).join(' ');
}

module.exports = {
  DEFAULTS: DEFAULTS,
  settingKey: settingKey,
  zonesMessage: zonesMessage
};
