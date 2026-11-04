// Pruebas del parseo de rutas de web/js/router.js. Se ejecutan con: node tests/js/router.test.js
const assert = require('assert');
const { parseHash } = require('../../web/js/router.js');

const S = ['inicio', 'casas', 'documentos', 'ajustes'];
const p = (h) => parseHash(h, S, 'inicio');

assert.deepStrictEqual(p('#/casas/nueva'), { current: 'casas', sub: 'nueva', volver: '' });
assert.deepStrictEqual(p('#/ajustes/caracteristicas'), { current: 'ajustes', sub: 'caracteristicas', volver: '' });
assert.deepStrictEqual(p(''), { current: 'inicio', sub: '', volver: '' });

// con parámetro válido: el sub se conserva sin el parámetro
assert.deepStrictEqual(p('#/ajustes/caracteristicas?volver=casas/nueva'),
  { current: 'ajustes', sub: 'caracteristicas', volver: 'casas/nueva' });
assert.strictEqual(p('#/ajustes/caracteristicas?volver=casas/12').volver, 'casas/12');
assert.strictEqual(p('#/ajustes/caracteristicas?volver=casas%2F12').volver, 'casas/12');

// parámetros externos o raros se ignoran
assert.strictEqual(p('#/ajustes/caracteristicas?volver=http://malo.example/').volver, '');
assert.strictEqual(p('#/ajustes/caracteristicas?volver=//malo.example').volver, '');
assert.strictEqual(p('#/ajustes/caracteristicas?volver=casas/../ajustes').volver, '');
assert.strictEqual(p('#/ajustes/caracteristicas?volver=documentos/3').volver, '');
assert.strictEqual(p('#/ajustes/caracteristicas?volver=%E0%A4%A').volver, '');
assert.strictEqual(p('#/ajustes/caracteristicas?volver=').volver, '');
assert.strictEqual(p('#/ajustes/caracteristicas?otro=1').sub, 'caracteristicas');

console.log('router.test.js: ok');
