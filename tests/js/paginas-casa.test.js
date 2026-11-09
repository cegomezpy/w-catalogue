// Pruebas de web/js/paginas-casa.js. Se ejecutan con: node tests/js/paginas-casa.test.js
const assert = require('assert');
const pc = require('../../web/js/paginas-casa.js');

const dists = [
  { id: 'una', huecos: 1 },
  { id: 'principal-2', huecos: 3 },
  { id: 'mosaico-4', huecos: 4 },
];
const house = [1, 2, 3, 4, 5, 6, 7, 8, 9];
const pages = [
  { distribucion: 'mosaico-4', fotos: [1, 2, 3, 4] },
  { distribucion: 'principal-2', fotos: [5, 6, 7] },
  { distribucion: 'una', fotos: [8] },
];
const snapshot = JSON.stringify(pages);

// de lo que se ve a lo que se guarda
assert.deepStrictEqual(
  pc.fromEffective([{ tipo: 'ficha', distribucion: 'una', fotos: [{ id: 3, url_min: 'x' }] }, { tipo: 'fotos', distribucion: 'una', fotos: [] }]),
  [{ distribucion: 'una', fotos: [3], pie: '' }, { distribucion: 'una', fotos: [], pie: '' }]);
assert.deepStrictEqual(pc.fromEffective(null), []);

// fotos en uso y libres
assert.deepStrictEqual([...pc.usedPhotos(pages)].sort(), [1, 2, 3, 4, 5, 6, 7, 8]);
assert.deepStrictEqual(pc.freePhotos(pages, house), [9]);
assert.ok(!pc.usedPhotos(pages, { page: 2, slot: 0 }).has(8));

// añadir: una página con la primera foto libre; sin libres, vacía
const added = pc.addPage(pages, house);
assert.strictEqual(added.length, 4);
assert.deepStrictEqual(added[3], { distribucion: 'una', fotos: [9], pie: '' });
assert.deepStrictEqual(pc.addPage(added, house)[4], { distribucion: 'una', fotos: [], pie: '' });

// quitar libera las fotos; la única página no se puede quitar
const removed = pc.removePage(pages, 1);
assert.strictEqual(removed.length, 2);
assert.deepStrictEqual(pc.freePhotos(removed, house), [5, 6, 7, 9]);
assert.strictEqual(pc.removePage([pages[0]], 0), null);
assert.strictEqual(pc.removePage(pages, 7), null);

// reordenar: la página 3 pasa a la posición 2; la de arriba es la ficha
const moved = pc.movePage(pages, 2, -1);
assert.deepStrictEqual(moved.map((p) => p.distribucion), ['mosaico-4', 'una', 'principal-2']);
assert.strictEqual(pc.movePage(pages, 0, -1), null);
assert.strictEqual(pc.movePage(pages, 2, 1), null);
assert.strictEqual(pc.pageTitle(0), 'Página 1 · ficha');
assert.strictEqual(pc.pageTitle(2), 'Página 3');

// distribución: conserva las fotos que caben, en los primeros huecos
assert.deepStrictEqual(pc.setDistribution(pages, 0, 'una', dists)[0], { distribucion: 'una', fotos: [1], pie: '' });
assert.deepStrictEqual(pc.setDistribution(pages, 2, 'mosaico-4', dists)[2], { distribucion: 'mosaico-4', fotos: [8], pie: '' });
assert.strictEqual(pc.setDistribution(pages, 0, 'inexistente', dists), null);

// foto de un hueco: la libre entra; una de otro hueco, no; la misma del hueco, sí
assert.deepStrictEqual(pc.setSlot(pages, 2, 0, 9)[2].fotos, [9]);
assert.strictEqual(pc.setSlot(pages, 2, 0, 1), null);
assert.deepStrictEqual(pc.setSlot(pages, 2, 0, 8)[2].fotos, [8]);
// el siguiente hueco vacío se llena; uno más allá, no
assert.deepStrictEqual(pc.setSlot([{ distribucion: 'principal-2', fotos: [1] }], 0, 1, 2)[0].fotos, [1, 2]);
assert.strictEqual(pc.setSlot([{ distribucion: 'principal-2', fotos: [1] }], 0, 2, 2), null);

// nada de lo anterior modificó la lista original
assert.strictEqual(JSON.stringify(pages), snapshot);

// formulario de creación: la casa elegida llega como número; sin casa no hay documento
assert.deepStrictEqual(pc.newDocumentPayload('12'), { tipo: 'catalogo_casa', casa_id: 12 });
assert.strictEqual(pc.newDocumentPayload(''), null);
assert.strictEqual(pc.newDocumentPayload(undefined), null);
assert.strictEqual(pc.newDocumentPayload('abc'), null);

console.log('paginas-casa.test.js: casos correctos');

// una página por foto libre: con 9 fotos y 8 usadas, una nueva; sin libres, null
const photoPages = pc.addPhotoPages(pages, house);
assert.deepStrictEqual(photoPages.slice(3), [{ distribucion: 'una', fotos: [9], pie: '' }]);
const few = pc.addPhotoPages([{ distribucion: 'una', fotos: [1] }], [1, 2, 3]);
assert.deepStrictEqual(few.map((p) => p.fotos), [[1], [2], [3]]);
assert.strictEqual(pc.addPhotoPages(photoPages, house), null);

// pie: solo a partir de la segunda página; no modifica la entrada
const footed = pc.setFooter(pages, 1, 'Vistas al mar');
assert.strictEqual(footed[1].pie, 'Vistas al mar');
assert.strictEqual(pc.setFooter(pages, 0, 'x'), null);
assert.strictEqual(pc.setFooter(pages, 9, 'x'), null);
assert.strictEqual(pc.setFooter(footed, 1, null)[1].pie, '');
assert.strictEqual(pc.fromEffective([{ distribucion: 'una', fotos: [], pie: 'Hola' }])[0].pie, 'Hola');
