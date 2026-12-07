var assert = require('node:assert');
var test = require('node:test');

var logic = require('../src/pkjs/settings_logic');

var KEYS = {REQUEST_SETTINGS: 10000, LANGUAGE: 10001, THEME: 10002, SHOW_DATE: 10003};

test('defaults are English, dark, with the date', function() {
  assert.deepStrictEqual(logic.defaults(), {language: 0, theme: 0, showDate: 1});
});

test('changedMessage sends only the changed fields, or all when the watch is unknown', function() {
  var after = {language: 1, theme: 0, showDate: 1};
  assert.deepStrictEqual(logic.changedMessage(logic.defaults(), after, KEYS), {'10001': 1});
  assert.deepStrictEqual(logic.changedMessage(after, after, KEYS), {});
  assert.deepStrictEqual(logic.changedMessage(null, after, KEYS), {'10001': 1, '10002': 0, '10003': 1});
});

test('fromPayload reads named and numbered keys and rejects the rest', function() {
  var expected = {language: 1, theme: 1, showDate: 0};
  assert.deepStrictEqual(logic.fromPayload({LANGUAGE: 1, THEME: 1, SHOW_DATE: 0}, KEYS), expected);
  assert.deepStrictEqual(logic.fromPayload({'10001': 1, '10002': 1, '10003': 0}, KEYS), expected);
  assert.strictEqual(logic.fromPayload({LANGUAGE: 1, THEME: 1}, KEYS), null);
  assert.strictEqual(logic.fromPayload({LANGUAGE: 2, THEME: 1, SHOW_DATE: 0}, KEYS), null);
  assert.strictEqual(logic.fromPayload(undefined, KEYS), null);
});

test('parseResponse accepts decoded and encoded JSON and rejects the rest', function() {
  var settings = {language: 1, theme: 0, showDate: 0};
  var json = JSON.stringify(settings);
  assert.deepStrictEqual(logic.parseResponse(json), settings);
  assert.deepStrictEqual(logic.parseResponse(encodeURIComponent(json)), settings);
  ['', undefined, 'CANCELLED', '%', 'null', '{}', '{"language":1,"theme":0,"showDate":true}',
    '{"language":0.5,"theme":0,"showDate":1}', '{"language":-1,"theme":0,"showDate":1}'].forEach(function(bad) {
    assert.strictEqual(logic.parseResponse(bad), null);
  });
});
