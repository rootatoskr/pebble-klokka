var assert = require('node:assert');
var test = require('node:test');
var vm = require('node:vm');

var logic = require('../src/pkjs/settings_logic');
var page = require('../src/pkjs/config_page');

var PREFIX = 'data:text/html;charset=utf-8;base64,';

function pageHtml(state) {
  var url = page.buildUrl(state);
  assert.ok(url.indexOf(PREFIX) === 0);
  return Buffer.from(url.slice(PREFIX.length), 'base64').toString('utf8');
}

function fakeElement() {
  return {
    hidden: true,
    value: '',
    checked: false,
    children: [],
    listeners: {},
    appendChild: function(child) {
      this.children.push(child);
    },
    addEventListener: function(name, handler) {
      this.listeners[name] = handler;
    }
  };
}

// Runs the page's script against a minimal DOM made of the ids in its HTML.
function runPage(state, search) {
  var html = pageHtml(state);
  var elements = {};
  html.match(/ id="[^"]+"/g).forEach(function(attr) {
    elements[attr.slice(5, -1)] = fakeElement();
  });
  var location = {search: search || '', href: ''};
  vm.runInNewContext(html.slice(html.indexOf('<script>') + 8, html.indexOf('</script>')), {
    location: location,
    document: {
      getElementById: function(id) {
        return elements[id];
      },
      createElement: fakeElement
    }
  });
  return {elements: elements, location: location};
}

function result(location, prefix) {
  assert.ok(location.href.indexOf(prefix) === 0, location.href);
  return logic.parseResponse(location.href.slice(prefix.length));
}

function other() {
  var settings = {};
  logic.FIELDS.forEach(function(field) {
    settings[field.name] = field.def === 0 ? field.max : 0;
  });
  return settings;
}

test('the page has a control for every field and shows its value', function() {
  [logic.defaults(), other()].forEach(function(settings) {
    var run = runPage({settings: settings, loaded: true});
    logic.FIELDS.forEach(function(field) {
      var element = run.elements[field.name];
      if (page.OPTIONS[field.name]) {
        assert.strictEqual(element.value, String(settings[field.name]));
        element.children.forEach(function(option) {
          assert.strictEqual(option.textContent, page.OPTIONS[field.name][option.value]);
        });
        assert.strictEqual(new Set(element.children.map(function(option) {
          return option.value;
        })).size, field.max + 1);
        assert.strictEqual(element.children.length, field.max + 1);
      } else {
        assert.strictEqual(field.max, 1);
        assert.strictEqual(element.checked, settings[field.name] === 1);
      }
    });
  });
});

test('Hour is the first way after Off to show that the phone is lost', function() {
  var run = runPage({settings: logic.defaults(), loaded: true});
  assert.deepStrictEqual(run.elements.phoneLost.children.map(function(option) {
    return option.textContent;
  }), ['Off', 'Hour', 'Icon', 'Corner', 'Outline']);
  assert.deepStrictEqual(run.elements.phoneLost.children.map(function(option) {
    return option.value;
  }), ['0', '4', '1', '2', '3']);
});

test('Save returns the edited settings to the phone app', function() {
  var run = runPage({settings: logic.defaults(), loaded: true});
  logic.FIELDS.forEach(function(field) {
    var element = run.elements[field.name];
    element.value = String(other()[field.name]);
    element.checked = other()[field.name] === 1;
    element.listeners.change();
  });
  run.elements.save.listeners.click();
  assert.deepStrictEqual(result(run.location, 'pebblejs://close#'), other());
});

test('Save goes to return_to when the emulator passes one', function() {
  var target = 'http://localhost:1234/close?';
  var run = runPage({settings: logic.defaults(), loaded: true}, '?return_to=' + encodeURIComponent(target));
  run.elements.save.listeners.click();
  assert.deepStrictEqual(result(run.location, target), logic.defaults());
});

test('without the watch settings the first Save only warns', function() {
  var run = runPage({settings: logic.defaults(), loaded: false});
  run.elements.save.listeners.click();
  assert.strictEqual(run.location.href, '');
  assert.strictEqual(run.elements['not-loaded'].hidden, false);
  run.elements.save.listeners.click();
  assert.deepStrictEqual(result(run.location, 'pebblejs://close#'), logic.defaults());
});
