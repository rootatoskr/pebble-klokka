var assert = require('node:assert');
var test = require('node:test');

var logic = require('../src/pkjs/settings_logic');

var KEYS = {
  REQUEST_SETTINGS: 10000,
  LANGUAGE: 10001,
  THEME: 10002,
  SHOW_DATE: 10003,
  STYLE: 10004,
  ACCENT: 10005,
  SHOW_WEEK: 10006,
  PHONE_LOST: 10007
};

// Every field at its maximum.
function other() {
  var settings = {};
  logic.FIELDS.forEach(function(field) {
    settings[field.name] = field.max;
  });
  return settings;
}

function payload(settings, named) {
  var result = {};
  logic.FIELDS.forEach(function(field) {
    result[named ? field.key : String(KEYS[field.key])] = settings[field.name];
  });
  return result;
}

test('the defaults', function() {
  assert.deepStrictEqual(logic.defaults(), {
    language: 0,
    theme: 0,
    showDate: 1,
    style: 0,
    accent: 0,
    showWeek: 0,
    phoneLost: 1
  });
});

test('every field has its own message key', function() {
  var used = logic.FIELDS.map(function(field) {
    return KEYS[field.key];
  });
  assert.ok(used.every(Boolean));
  assert.strictEqual(new Set(used).size, logic.FIELDS.length);
});

test('changedMessage sends only the changed fields, or all when the watch is unknown', function() {
  logic.FIELDS.forEach(function(field) {
    var after = logic.defaults();
    after[field.name] = field.def === 0 ? field.max : 0;
    var expected = {};
    expected[String(KEYS[field.key])] = after[field.name];
    assert.deepStrictEqual(logic.changedMessage(logic.defaults(), after, KEYS), expected);
  });
  assert.deepStrictEqual(logic.changedMessage(other(), other(), KEYS), {});
  assert.deepStrictEqual(logic.changedMessage(null, other(), KEYS), payload(other(), false));
});

test('fromPayload reads named and numbered keys', function() {
  assert.deepStrictEqual(logic.fromPayload(payload(other(), true), KEYS), other());
  assert.deepStrictEqual(logic.fromPayload(payload(other(), false), KEYS), other());
  assert.strictEqual(logic.fromPayload(undefined, KEYS), null);
});

test('a missing or wrong field spoils the whole answer and the whole page result', function() {
  logic.FIELDS.forEach(function(field) {
    [undefined, -1, field.max + 1, 0.5, '1', true].forEach(function(bad) {
      var settings = logic.defaults();
      settings[field.name] = bad;
      assert.strictEqual(logic.fromPayload(payload(settings, true), KEYS), null, field.name + ' ' + bad);
      assert.strictEqual(logic.parseResponse(JSON.stringify(settings)), null, field.name + ' ' + bad);
    });
  });
});

test('parseResponse accepts decoded and encoded JSON and rejects the rest', function() {
  var json = JSON.stringify(other());
  assert.deepStrictEqual(logic.parseResponse(json), other());
  assert.deepStrictEqual(logic.parseResponse(encodeURIComponent(json)), other());
  ['', undefined, 'CANCELLED', '%', 'null', '{}'].forEach(function(bad) {
    assert.strictEqual(logic.parseResponse(bad), null);
  });
});

test('settings stored before a field was added count as not loaded', function() {
  var storage = {getItem: function() {
    return '{"language":1,"theme":1,"showDate":1}';
  }};
  assert.strictEqual(logic.readStored(storage), null);
});
