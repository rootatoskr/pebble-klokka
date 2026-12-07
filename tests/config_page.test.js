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

test('the page shows the settings it was given', function() {
  var run = runPage({settings: {language: 1, theme: 1, showDate: 0}, loaded: true});
  assert.strictEqual(run.elements.language.value, '1');
  assert.strictEqual(run.elements.theme.value, '1');
  assert.strictEqual(run.elements.showDate.checked, false);
  assert.deepStrictEqual(run.elements.language.children.map(function(option) {
    return option.textContent;
  }), ['English', 'Norwegian (Bokmål)']);
});

test('every select has one option per value the watch accepts', function() {
  ['language', 'theme'].forEach(function(name) {
    var field = logic.FIELDS.filter(function(f) { return f.name === name; })[0];
    assert.strictEqual(page.OPTIONS[name].length, field.max + 1);
  });
});

test('Save returns the edited settings to the phone app', function() {
  var run = runPage({settings: logic.defaults(), loaded: true});
  run.elements.language.value = '1';
  run.elements.language.listeners.change();
  run.elements.theme.value = '1';
  run.elements.theme.listeners.change();
  run.elements.showDate.checked = false;
  run.elements.showDate.listeners.change();
  run.elements.save.listeners.click();
  assert.deepStrictEqual(result(run.location, 'pebblejs://close#'), {language: 1, theme: 1, showDate: 0});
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
