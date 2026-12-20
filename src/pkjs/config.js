// The settings page, as Clay describes it:
// https://developer.repebble.com/guides/user-interfaces/app-configuration/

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
    type: 'submit',
    defaultValue: 'Save'
  }
];
