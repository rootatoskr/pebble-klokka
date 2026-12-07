var assert = require('node:assert');
var Module = require('node:module');
var path = require('node:path');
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

// ``message_keys`` exists only inside the Pebble build; here it resolves to the numbers above.
var FAKE_KEYS_PATH = path.join(__dirname, 'message_keys.fake');
require.cache[FAKE_KEYS_PATH] = {id: FAKE_KEYS_PATH, filename: FAKE_KEYS_PATH, loaded: true, exports: KEYS};
var originalResolve = Module._resolveFilename;
Module._resolveFilename = function(request) {
  return request === 'message_keys' ? FAKE_KEYS_PATH : originalResolve.apply(this, arguments);
};

// Loads ``index.js`` afresh with a stand-in for the Pebble runtime. Every message sent waits in
// ``sent`` until the test acknowledges or rejects it.
function loadApp() {
  var values = {};
  var pebble = {
    handlers: {},
    sent: [],
    opened: [],
    addEventListener: function(name, handler) {
      this.handlers[name] = handler;
    },
    sendAppMessage: function(message, onSuccess, onFailure) {
      this.sent.push({message: message, ack: onSuccess, nack: onFailure});
    },
    openURL: function(url) {
      this.opened.push(url);
    }
  };
  global.Pebble = pebble;
  Object.defineProperty(global, 'localStorage', {configurable: true, value: {
    getItem: function(key) {
      return key in values ? values[key] : null;
    },
    setItem: function(key, value) {
      values[key] = String(value);
    }
  }});
  delete require.cache[require.resolve('../src/pkjs/index')];
  require('../src/pkjs/index');
  return pebble;
}

function payload(settings) {
  var result = {};
  logic.FIELDS.forEach(function(field) {
    result[field.key] = settings[field.name];
  });
  return result;
}

test('ready asks the watch for its settings', function() {
  var pebble = loadApp();
  pebble.handlers.ready();
  assert.deepStrictEqual(pebble.sent[0].message, {'10000': 1});
});

test('the answer of the watch is stored and shown on the page', function() {
  var pebble = loadApp();
  var settings = logic.defaults();
  settings.language = 1;
  settings.showDate = 0;
  pebble.handlers.appmessage({payload: payload(settings)});
  assert.deepStrictEqual(logic.readStored(localStorage), settings);
  pebble.handlers.showConfiguration();
  var html = Buffer.from(pebble.opened[0].split(',')[1], 'base64').toString('utf8');
  assert.ok(html.indexOf(JSON.stringify({settings: settings, loaded: true})) > 0);
});

test('saving sends the changed fields, and the phone keeps only what the watch confirms', function() {
  var pebble = loadApp();
  pebble.handlers.appmessage({payload: payload(logic.defaults())});
  var settings = logic.defaults();
  settings.language = 1;
  pebble.handlers.webviewclosed({response: JSON.stringify(settings)});
  assert.deepStrictEqual(pebble.sent[0].message, {'10001': 1});
  assert.strictEqual(logic.readStored(localStorage).language, 0);
});

test('nothing is sent when nothing changed or the page was closed', function() {
  var pebble = loadApp();
  pebble.handlers.appmessage({payload: payload(logic.defaults())});
  pebble.handlers.webviewclosed({response: JSON.stringify(logic.defaults())});
  pebble.handlers.webviewclosed({response: ''});
  assert.strictEqual(pebble.sent.length, 0);
});

test('a failed message is sent three times, then the next one goes', function(t) {
  t.mock.timers.enable({apis: ['setTimeout']});
  var pebble = loadApp();
  pebble.handlers.ready();
  pebble.handlers.webviewclosed({response: JSON.stringify(logic.defaults())});
  for (var i = 0; i < 3; i++) {
    assert.deepStrictEqual(pebble.sent[i].message, {'10000': 1});
    pebble.sent[i].nack();
    t.mock.timers.tick(1000);
  }
  assert.strictEqual(pebble.sent.length, 4);
  assert.deepStrictEqual(pebble.sent[3].message, logic.changedMessage(null, logic.defaults(), KEYS));
});
