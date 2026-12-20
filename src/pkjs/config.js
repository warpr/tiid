// The settings page, as Clay describes it:
// https://developer.repebble.com/guides/user-interfaces/app-configuration/

var night = require('./night');
var places = require('./places');
var zones = require('./zones');

var zoneOptions = places.map(function(place) {
  var labels = place.slice(2).join('/');
  return {
    label: place[1] === labels ? labels : place[1] + ' (' + labels + ')',
    value: place[0]
  };
});

var zoneSelects = zones.DEFAULTS.map(function(timeZone, index) {
  return {
    type: 'select',
    messageKey: zones.settingKey(index),
    label: 'Zone ' + (index + 1),
    defaultValue: timeZone,
    options: zoneOptions
  };
});

var hourOptions = [];
for (var hour = 0; hour < 24; hour++) {
  hourOptions.push({ label: hour + ':00', value: String(hour) });
}

module.exports = [
  {
    type: 'heading',
    defaultValue: 'tiid'
  },
  {
    type: 'section',
    items: [
      {
        type: 'heading',
        defaultValue: 'Time zones'
      },
      {
        type: 'text',
        defaultValue: 'Shown from west to east.'
      }
    ].concat(zoneSelects)
  },
  {
    type: 'section',
    items: [
      {
        type: 'heading',
        defaultValue: 'Night'
      },
      {
        type: 'text',
        defaultValue: 'Shows sleep and the dark theme at night, steps and the light theme by day.'
      },
      {
        type: 'select',
        messageKey: 'NIGHT_START',
        label: 'Starts at',
        defaultValue: night.DEFAULT_START,
        options: hourOptions
      },
      {
        type: 'select',
        messageKey: 'NIGHT_END',
        label: 'Ends at',
        defaultValue: night.DEFAULT_END,
        options: hourOptions
      }
    ]
  },
  {
    type: 'submit',
    defaultValue: 'Save'
  }
];
