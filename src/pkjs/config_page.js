var BASE64_ALPHABET = 'ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/';

// The page travels to the phone app inside a data URI. The codec is written out because ``btoa``
// is not available in every PebbleKit JS runtime.
function utf8ToBase64(string, alphabet) {
  var bytes = [];
  for (var i = 0; i < string.length; i++) {
    var code = string.charCodeAt(i);
    if (code >= 0xD800 && code <= 0xDBFF && i + 1 < string.length) {
      code = 0x10000 + ((code - 0xD800) << 10) + (string.charCodeAt(++i) - 0xDC00);
    }
    if (code < 0x80) {
      bytes.push(code);
    } else if (code < 0x800) {
      bytes.push(0xC0 | (code >> 6), 0x80 | (code & 63));
    } else if (code < 0x10000) {
      bytes.push(0xE0 | (code >> 12), 0x80 | ((code >> 6) & 63), 0x80 | (code & 63));
    } else {
      bytes.push(0xF0 | (code >> 18), 0x80 | ((code >> 12) & 63), 0x80 | ((code >> 6) & 63),
                 0x80 | (code & 63));
    }
  }
  var result = '';
  for (var j = 0; j < bytes.length; j += 3) {
    var a = bytes[j];
    var b = bytes[j + 1];
    var c = bytes[j + 2];
    result += alphabet.charAt(a >> 2) + alphabet.charAt(((a & 3) << 4) | (b >> 4)) +
      (j + 1 < bytes.length ? alphabet.charAt(((b & 15) << 2) | (c >> 6)) : '=') +
      (j + 2 < bytes.length ? alphabet.charAt(c & 63) : '=');
  }
  return result;
}

var STYLE = [
  ':root{color-scheme:light dark;--bg:#fff;--fg:#111;--muted:#666;--border:#bbb;',
  '--accent:#0a58ca;--danger:#b3261e;--danger-bg:#fdecea}',
  '@media(prefers-color-scheme:dark){:root{--bg:#121212;--fg:#eee;--muted:#aaa;',
  '--border:#555;--accent:#3d7fe0;--danger:#ff8a80;--danger-bg:#3a1c1c}}',
  'body{margin:0;padding:16px;background:var(--bg);color:var(--fg);',
  'font:16px/1.4 -apple-system,system-ui,sans-serif}',
  'h1{font-size:20px;margin:0 0 12px}',
  'label{display:block;margin:12px 0 4px;color:var(--muted);font-size:14px}',
  'select{display:block;width:100%;box-sizing:border-box;padding:10px;',
  'font:inherit;color:inherit;background:transparent;border:1px solid var(--border);border-radius:8px}',
  '.choice{display:flex;align-items:center;gap:8px;margin:12px 0;color:var(--fg);font-size:16px}',
  '.choice input{width:20px;height:20px;margin:0}',
  '.message{margin:12px 0;padding:10px 12px;border-radius:8px;background:var(--danger-bg);',
  'color:var(--danger)}',
  'button{display:block;width:100%;margin-top:16px;padding:14px;font:inherit;',
  'font-weight:600;color:#fff;background:var(--accent);border:0;border-radius:8px}'
].join('');

// The values of every select, in the order of the watch's enums.
var OPTIONS = {
  language: ['English', 'Norwegian (Bokm\u00e5l)'],
  theme: ['Dark', 'Light'],
  style: ['Classic', 'Split', 'Banner'],
  accent: ['White (black in the light theme)', 'Red', 'Green', 'Blue', 'Purple'],
  phoneLost: ['Off', 'Icon', 'Corner', 'Outline', 'Hour']
};

// The order on the page where it is not that of the values.
var ORDER = {
  phoneLost: [0, 4, 1, 2, 3]
};

var BODY = [
  '<h1>Klokka</h1>',
  '<div id="not-loaded" class="message" hidden>Watch settings not loaded yet. ',
  'Save again to overwrite them with these values.</div>',
  '<label for="language">Language</label><select id="language"></select>',
  '<label for="style">Style</label><select id="style"></select>',
  '<label for="theme">Theme</label><select id="theme"></select>',
  '<label for="accent">Accent color</label><select id="accent"></select>',
  '<label class="choice"><input type="checkbox" id="showDate"><span>Show the date</span></label>',
  '<label class="choice"><input type="checkbox" id="showWeek"><span>Show the week number</span></label>',
  '<label for="phoneLost">When the phone disconnects</label><select id="phoneLost"></select>',
  '<button id="save">Save</button>'
].join('');

// Runs inside the page. ``state``, ``OPTIONS`` and ``ORDER`` are defined before it.
function pageMain() {
  var settings = JSON.parse(JSON.stringify(state.settings));
  var notLoaded = document.getElementById('not-loaded');
  var warned = false;

  Object.keys(OPTIONS).forEach(function(name) {
    var select = document.getElementById(name);
    var order = ORDER[name] || Object.keys(OPTIONS[name]);
    order.forEach(function(value) {
      var option = document.createElement('option');
      option.value = String(value);
      option.textContent = OPTIONS[name][value];
      select.appendChild(option);
    });
    select.value = String(settings[name]);
    select.addEventListener('change', function() {
      settings[name] = Number(select.value);
    });
  });

  ['showDate', 'showWeek'].forEach(function(name) {
    var box = document.getElementById(name);
    box.checked = settings[name] === 1;
    box.addEventListener('change', function() {
      settings[name] = box.checked ? 1 : 0;
    });
  });

  // Without the watch's settings the page shows defaults, which may differ from the watch, so the
  // first tap only warns and the second one sends.
  document.getElementById('save').addEventListener('click', function() {
    if (!state.loaded && !warned) {
      warned = true;
      notLoaded.hidden = false;
      return;
    }
    // The emulator passes the address to return to, the phone app uses a fixed one.
    var match = location.search.match(/[?&]return_to=([^&]*)/);
    var target = match ? decodeURIComponent(match[1]) : 'pebblejs://close#';
    location.href = target + encodeURIComponent(JSON.stringify(settings));
  });
}

// ``state``: ``settings`` (stored on the phone, or the defaults) and ``loaded`` (whether the
// settings came from the watch).
function buildUrl(state) {
  var html = '<!DOCTYPE html><html lang="en"><head><meta charset="utf-8">' +
    '<meta name="viewport" content="width=device-width,initial-scale=1">' +
    '<title>Klokka</title><style>' + STYLE + '</style></head><body>' + BODY +
    '<script>var state=' + JSON.stringify(state) + ';' +
    'var OPTIONS=' + JSON.stringify(OPTIONS) + ';' +
    'var ORDER=' + JSON.stringify(ORDER) + ';' +
    '(' + pageMain.toString() + ')();</script></body></html>';
  return 'data:text/html;charset=utf-8;base64,' + utf8ToBase64(html, BASE64_ALPHABET);
}

module.exports = {
  OPTIONS: OPTIONS,
  buildUrl: buildUrl
};
