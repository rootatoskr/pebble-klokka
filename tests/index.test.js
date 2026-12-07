var assert = require('node:assert');
var test = require('node:test');

// Loads ``index.js`` afresh with a stand-in for the Pebble runtime.
function loadApp() {
  var pebble = {
    handlers: {},
    addEventListener: function(name, handler) {
      this.handlers[name] = handler;
    }
  };
  global.Pebble = pebble;
  delete require.cache[require.resolve('../src/pkjs/index')];
  require('../src/pkjs/index');
  return pebble;
}

test('index.js listens to ready', function() {
  var pebble = loadApp();
  assert.strictEqual(typeof pebble.handlers.ready, 'function');
  pebble.handlers.ready();
});
