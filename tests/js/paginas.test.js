// Pruebas de web/js/paginas.js. Se ejecutan con: node tests/js/paginas.test.js
const assert = require('assert');
const { previewPage } = require('../../web/js/paginas.js');

// catálogo de 4 casas en Instagram 4:5: portada y 4 páginas de 1350 px
const kinds = ['portada', 'casa', 'casa', 'casa', 'casa'];
const tops = [0, 1350, 2700, 4050, 5400];

assert.deepStrictEqual(previewPage(kinds, tops, 0), { index: 0, top: 0, label: 'Portada', hasPrev: false, hasNext: true });
// la página siguiente a la portada es la primera casa (escenario "Páginas de un catálogo")
assert.deepStrictEqual(previewPage(kinds, tops, 1), { index: 1, top: 1350, label: 'Casa 1 / 4', hasPrev: true, hasNext: true });
// la segunda casa se numera igual que su cabecera: "2 / 4"
assert.strictEqual(previewPage(kinds, tops, 2).label, 'Casa 2 / 4');
assert.deepStrictEqual(previewPage(kinds, tops, 4), { index: 4, top: 5400, label: 'Casa 4 / 4', hasPrev: true, hasNext: false });

// fuera de rango (p. ej. se quitó una casa y se refrescó): se ajusta a la última o a la primera
assert.strictEqual(previewPage(kinds, tops, 9).index, 4);
assert.strictEqual(previewPage(['portada', 'casa', 'casa'], [0, 1920, 3840], 4).label, 'Casa 2 / 2');
assert.strictEqual(previewPage(kinds, tops, -3).index, 0);
assert.strictEqual(previewPage(kinds, tops, undefined).index, 0);
assert.strictEqual(previewPage(kinds, tops, 'x').index, 0);
assert.strictEqual(previewPage(kinds, tops, 2.7).index, 2);

// sin posiciones conocidas, arriba del todo
assert.strictEqual(previewPage(kinds, [], 3).top, 0);

// un flyer (una página) o un documento sin páginas no necesitan selector
assert.strictEqual(previewPage(['casa'], [0], 0), null);
assert.strictEqual(previewPage([], [], 0), null);
assert.strictEqual(previewPage(null, null, 0), null);

// catálogo de una casa: portada y tres páginas (ficha y dos de fotos), numeradas sin contar la portada
const single = ['portada', 'casa', 'fotos', 'fotos'];
assert.strictEqual(previewPage(single, [0, 1350, 2700, 4050], 0, true).label, 'Portada');
assert.strictEqual(previewPage(single, [0, 1350, 2700, 4050], 1, true).label, 'Página 1 de 3');
assert.strictEqual(previewPage(single, [0, 1350, 2700, 4050], 3, true).label, 'Página 3 de 3');
// sin portada, con una sola página no hace falta selector; con varias sí
assert.strictEqual(previewPage(['casa'], [0], 0, true), null);
assert.strictEqual(previewPage(['casa', 'fotos'], [0, 1350], 1, true).label, 'Página 2 de 2');

console.log('paginas.test.js: casos correctos');
