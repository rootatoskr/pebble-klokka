// Pure settings logic for the phone: defaults, validation, the message to the watch, reading the
// watch's answer, localStorage and the page result. No Pebble or DOM here, so Node tests run it.

var STORAGE_KEY = 'settings';

// The same values and defaults as in settings.c on the watch.
var FIELDS = [
  // 0 = English, 1 = Norwegian.
  {name: 'language', key: 'LANGUAGE', max: 1, def: 0},
  // 0 = dark, 1 = light.
  {name: 'theme', key: 'THEME', max: 1, def: 0},
  {name: 'showDate', key: 'SHOW_DATE', max: 1, def: 1},
  // 0 = Classic, 1 = Split, 2 = Banner.
  {name: 'style', key: 'STYLE', max: 2, def: 0},
  // In the order of ``Accent`` in color_core.h.
  {name: 'accent', key: 'ACCENT', max: 4, def: 0},
  {name: 'showWeek', key: 'SHOW_WEEK', max: 1, def: 0},
  // 0 = off, 1 = icon, 2 = corner, 3 = outline, 4 = hour.
  {name: 'phoneLost', key: 'PHONE_LOST', max: 4, def: 4}
];

function defaults() {
  var settings = {};
  FIELDS.forEach(function(field) {
    settings[field.name] = field.def;
  });
  return settings;
}

// Only the known fields, or null if any of them is missing or out of range.
function clean(settings) {
  if (!settings || typeof settings !== 'object') {
    return null;
  }
  var result = {};
  for (var i = 0; i < FIELDS.length; i++) {
    var value = settings[FIELDS[i].name];
    if (typeof value !== 'number' || value !== Math.floor(value) || value < 0 || value > FIELDS[i].max) {
      return null;
    }
    result[FIELDS[i].name] = value;
  }
  return result;
}

function parse(json) {
  try {
    return clean(JSON.parse(json));
  } catch (e) {
    return null;
  }
}

// The message for the watch with only the fields that differ from ``before``. Without ``before``
// (the watch's settings never arrived) every field is sent.
function changedMessage(before, after, keys) {
  var message = {};
  FIELDS.forEach(function(field) {
    if (!before || before[field.name] !== after[field.name]) {
      message[String(keys[field.key])] = after[field.name];
    }
  });
  return message;
}

// Reads the watch's answer, whose keys may be names or numbers. Returns null unless it is complete.
function fromPayload(payload, keys) {
  if (!payload) {
    return null;
  }
  var settings = {};
  FIELDS.forEach(function(field) {
    var named = payload[field.key];
    settings[field.name] = named !== undefined ? named : payload[String(keys[field.key])];
  });
  return clean(settings);
}

function readStored(storage) {
  return parse(storage.getItem(STORAGE_KEY));
}

function store(storage, settings) {
  storage.setItem(STORAGE_KEY, JSON.stringify(settings));
}

// The page returns encodeURIComponent(JSON). The phone app decodes it once before
// ``webviewclosed``; a still encoded string is accepted too.
function parseResponse(response) {
  if (!response) {
    return null;
  }
  var settings = parse(response);
  if (settings) {
    return settings;
  }
  try {
    return parse(decodeURIComponent(response));
  } catch (e) {
    return null;
  }
}

module.exports = {
  FIELDS: FIELDS,
  defaults: defaults,
  changedMessage: changedMessage,
  fromPayload: fromPayload,
  readStored: readStored,
  store: store,
  parseResponse: parseResponse
};
