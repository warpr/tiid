// Phone side of the watchface. Clay shows the settings page described in config.js and
// keeps the chosen values on the phone; the watch only gets what it has to show.

var Clay = require('@rebble/clay');
var clayConfig = require('./config');
var zones = require('./zones');

// Clay would send the chosen values to the watch as they are, so handle its events here.
var clay = new Clay(clayConfig, null, { autoHandleEvents: false });

// Look slightly ahead, so that a phone whose clock is a little behind the watch's
// doesn't answer with the old offsets when the clocks have just changed.
var LOOK_AHEAD_MS = 60 * 1000;

function sendZones() {
  var settings = JSON.parse(localStorage.getItem('clay-settings')) || {};
  var message = zones.zonesMessage(settings, Date.now() + LOOK_AHEAD_MS);
  if (!message) {
    console.log('Could not work out the time zones');
    return;
  }
  Pebble.sendAppMessage({ ZONES: message }, null, function() {
    console.log('Could not send the time zones');
  });
}

Pebble.addEventListener('ready', sendZones);

// The only message the watch sends is a request for the zones.
Pebble.addEventListener('appmessage', sendZones);

Pebble.addEventListener('showConfiguration', function() {
  Pebble.openURL(clay.generateUrl());
});

Pebble.addEventListener('webviewclosed', function(e) {
  if (!e || !e.response || e.response === 'CANCELLED') {
    return;
  }
  clay.getSettings(e.response, false);  // Saves them on the phone.
  sendZones();
});
