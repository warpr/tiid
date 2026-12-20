// Phone side of the watchface. Clay shows the settings page described in config.js and
// keeps the chosen values on the phone; the watch only gets what it has to show.

var Clay = require('@rebble/clay');
var clayConfig = require('./config');
var night = require('./night');
var zones = require('./zones');

// Clay would send the chosen values to the watch as they are, so handle its events here.
var clay = new Clay(clayConfig, null, { autoHandleEvents: false });

// Look slightly ahead, so that a phone whose clock is a little behind the watch's
// doesn't answer with the old offsets when the clocks have just changed.
var LOOK_AHEAD_MS = 60 * 1000;

function sendSettings() {
  var settings = JSON.parse(localStorage.getItem('clay-settings')) || {};
  var message = {
    NIGHT_START: settings.NIGHT_START || night.DEFAULT_START,
    NIGHT_END: settings.NIGHT_END || night.DEFAULT_END
  };
  var zonesMessage = zones.zonesMessage(settings, Date.now() + LOOK_AHEAD_MS);
  if (zonesMessage) {
    message.ZONES = zonesMessage;
  } else {
    console.log('Could not work out the time zones');
  }
  Pebble.sendAppMessage(message, null, function() {
    console.log('Could not send the settings');
  });
}

Pebble.addEventListener('ready', sendSettings);

// The only message the watch sends is a request for the settings.
Pebble.addEventListener('appmessage', sendSettings);

Pebble.addEventListener('showConfiguration', function() {
  Pebble.openURL(clay.generateUrl());
});

Pebble.addEventListener('webviewclosed', function(e) {
  if (!e || !e.response || e.response === 'CANCELLED') {
    return;
  }
  clay.getSettings(e.response, false);  // Saves them on the phone.
  sendSettings();
});
