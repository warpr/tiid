// Phone side of the watchface. Clay shows the settings page described in
// config.js and sends the chosen values to the watch when it is saved.

var Clay = require('@rebble/clay');
var clayConfig = require('./config');

new Clay(clayConfig);
