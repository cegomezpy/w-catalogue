// Pruebas de web/js/contraste.js. Se ejecutan con: node tests/js/contraste.test.js
// Recorren tests/fixtures/contraste.json, el mismo que tests/test_theme.cpp: el JS de la vista previa y el
// C++ de los documentos deben dar exactamente los mismos colores.
const assert = require('assert');
const { luminance, contrast, onColor, accentText } = require('../../web/js/contraste.js');
const fixture = require('../fixtures/contraste.json');

// Tono en grados y croma (máx − mín de los canales, 0..255) de un #RRGGBB.
function toneOf(hex) {
  const [r, g, b] = [1, 3, 5].map((i) => parseInt(hex.substr(i, 2), 16));
  const max = Math.max(r, g, b), min = Math.min(r, g, b), d = max - min;
  if (d === 0) return { hue: 0, chroma: 0 };
  let h;
  if (max === r) h = (60 * (g - b)) / d;
  else if (max === g) h = 60 * ((b - r) / d + 2);
  else h = 60 * ((r - g) / d + 4);
  return { hue: h < 0 ? h + 360 : h, chroma: d };
}

function hueDistance(a, b) {
  const d = Math.abs(a - b);
  return Math.min(d, 360 - d);
}

for (const c of fixture.sobre) {
  const name = c.caso + ' (' + c.fondo + ')';
  assert.strictEqual(onColor(c.fondo), c.sobre, name);
  assert.ok(contrast(c.fondo, onColor(c.fondo)) >= 4.5, name + ': contraste < 4.5');
}

for (const c of fixture.acentos) {
  const name = c.caso + ' (' + c.acento + ' sobre ' + c.terciario + ')';
  const texto = accentText(c.acento, c.terciario);
  assert.strictEqual(texto, c.texto, name);
  assert.ok(contrast(texto, c.terciario) >= 3, name + ': contraste < 3');
  if (c.ajuste === 'ninguno') {
    assert.strictEqual(texto, c.acento, name);
    continue;
  }
  assert.notStrictEqual(texto, c.acento, name);
  if (c.ajuste === 'aclarar') assert.ok(luminance(texto) > luminance(c.acento), name + ': no se aclaró');
  else assert.ok(luminance(texto) < luminance(c.acento), name + ': no se oscureció');
  // mismo tono: ±1°, o el error de redondear a #RRGGBB si el resultado es casi gris
  const antes = toneOf(c.acento), despues = toneOf(texto);
  if (antes.chroma === 0) {
    assert.strictEqual(despues.chroma, 0, name + ': un gris debe seguir gris');
  } else {
    assert.ok(despues.chroma > 0, name + ': perdió el tono');
    const tol = Math.max(1, 120 / despues.chroma);
    assert.ok(hueDistance(antes.hue, despues.hue) <= tol, name + ': el tono cambió ' + hueDistance(antes.hue, despues.hue).toFixed(2) + '°');
  }
}

// las minúsculas se aceptan y el resultado sale en mayúsculas, como el tema guardado
assert.strictEqual(accentText('#d6e7ff', '#010042'), '#D6E7FF');
assert.strictEqual(onColor('#010042'), onColor('#010042'.toLowerCase()));
console.log('contraste.test.js: ' + (fixture.sobre.length + fixture.acentos.length) + ' casos correctos');
