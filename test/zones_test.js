// Tests for src/pkjs/zones.js and the list of places. Run with bin/test.

var assert = require('assert');
var places = require('../src/pkjs/places');
var zones = require('../src/pkjs/zones');

function at(text) {
  return Date.parse(text);
}

function choose(timeZones) {
  var settings = {};
  timeZones.forEach(function(timeZone, index) {
    settings[zones.settingKey(index)] = timeZone;
  });
  return settings;
}

function expect(what, settings, time, expected) {
  assert.strictEqual(zones.zonesMessage(settings, at(time)), expected, what);
  console.log('ok   ' + what + ': ' + expected);
}

expect('defaults in winter', {}, '2026-12-20T09:00:00Z', 'PST-8 EST-5 UTC0 CET1 GST4 KST9');
expect('defaults in summer', {}, '2026-07-01T09:00:00Z', 'PDT-7 EDT-4 UTC0 CEST2 GST4 KST9');

// The clocks change in the EU on 28 March and in the US on 14 March 2027.
expect('before the EU change', {}, '2027-03-28T00:59:59Z', 'PDT-7 EDT-4 UTC0 CET1 GST4 KST9');
expect('after the EU change', {}, '2027-03-28T01:00:00Z', 'PDT-7 EDT-4 UTC0 CEST2 GST4 KST9');

// Miami and Guayaquil share an offset only in winter. The order of the dropdowns
// decides between equal offsets.
var original = choose(['UTC', 'America/Los_Angeles', 'America/New_York', 'Europe/London',
                       'America/Guayaquil', 'Europe/Madrid']);
expect('the original zones in winter', original, '2026-12-20T09:00:00Z',
       'PST-8 EST-5 ECT-5 UTC0 GMT0 CET1');
expect('the original zones in summer', original, '2026-07-01T09:00:00Z',
       'PDT-7 ECT-5 EDT-4 UTC0 BST1 CEST2');

// Summer is in January in the south.
var south = choose(['America/Santiago', 'Australia/Sydney', 'Australia/Brisbane',
                    'Pacific/Auckland', 'Pacific/Kiritimati', 'Pacific/Pago_Pago']);
expect('the south in January', south, '2027-01-15T12:00:00Z',
       'SST-11 CLST-3 AEST10 AEDT11 NZDT13 LINT14');
expect('the south in July', south, '2027-07-15T12:00:00Z',
       'SST-11 CLT-4 AEST10 AEST10 NZST12 LINT14');

var same = ['Asia/Tokyo', 'Asia/Tokyo', 'Asia/Tokyo', 'Asia/Tokyo', 'Asia/Tokyo', 'Asia/Tokyo'];
expect('the same zone six times', choose(same), '2027-01-15T12:00:00Z',
       'JST9 JST9 JST9 JST9 JST9 JST9');
expect('an unknown place falls back to the default', choose(['Nowhere/Town']),
       '2026-12-20T09:00:00Z', 'PST-8 EST-5 UTC0 CET1 GST4 KST9');

// Every place has to fit the band and give a message the watch accepts.
var seen = {};
places.forEach(function(place) {
  assert(!seen[place[0]], place[0] + ' is listed twice');
  seen[place[0]] = true;
  place.slice(2).forEach(function(label) {
    assert(/^[A-Z]{1,4}$/.test(label), place[0] + ' has an invalid label: ' + label);
  });
  ['2027-01-15T12:00:00Z', '2027-07-15T12:00:00Z'].forEach(function(time) {
    var message = zones.zonesMessage(choose([place[0]]), at(time));
    assert(/^([A-Z]{1,4}-?\d+( |$)){6}$/.test(message), place[0] + ': ' + message);
  });
});
console.log('ok   all ' + places.length + ' places');

// The emulator has no time zone data.
var realIntl = Intl;
Intl = undefined;
assert.strictEqual(zones.zonesMessage({}, at('2026-12-20T09:00:00Z')), null);
Intl = realIntl;
console.log('ok   nothing to send without time zone data');

console.log('\nall passed');
