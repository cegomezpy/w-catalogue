// Pruebas de web/js/borrador.js. Se ejecutan con: node tests/js/borrador.test.js
const assert = require('assert');
const { snapshot, applyDraft, isDirty } = require('../../web/js/borrador.js');

const catalog = [
  { id: 1, tipo: 'bool' },
  { id: 2, tipo: 'numero' },
  { id: 3, tipo: 'texto' },
  { id: 4, tipo: 'opcion', opciones: ['A', 'B'] },
  { id: 5, tipo: 'multiopcion', opciones: ['x', 'y', 'z'] },
];
const base = {
  f: { titulo: '', cuartos: '', estado: 'disponible' },
  coordsText: '',
  values: { 1: false, 2: '', 3: '', 4: '', 5: [] },
};

// snapshot copia y no comparte referencias
const f = { titulo: 'Casa', cuartos: 3, estado: 'disponible' };
const values = { 1: true, 5: ['x'] };
const snap = snapshot(f, '23.1, -82.3', values);
values[5].push('y');
f.titulo = 'Otra';
assert.deepStrictEqual(snap, { f: { titulo: 'Casa', cuartos: 3, estado: 'disponible' }, coordsText: '23.1, -82.3', values: { 1: true, 5: ['x'] } });

// aplicar un borrador completo
let r = applyDraft(
  { f: { titulo: 'Miramar', cuartos: '4' }, coordsText: '1, 2', values: { 1: true, 2: 7, 3: 'hola', 4: 'B', 5: ['y', 'z'] } },
  base, catalog);
assert.strictEqual(r.f.titulo, 'Miramar');
assert.strictEqual(r.f.cuartos, '4');
assert.strictEqual(r.f.estado, 'disponible'); // lo no incluido conserva el valor de partida
assert.strictEqual(r.coordsText, '1, 2');
assert.deepStrictEqual(r.values, { 1: true, 2: '7', 3: 'hola', 4: 'B', 5: ['y', 'z'] });
assert.strictEqual(base.f.titulo, ''); // no modifica la base

// característica eliminada o desactivada (id 99 no está en el catálogo): se ignora sin error
r = applyDraft({ values: { 99: true, 1: true } }, base, catalog);
assert.deepStrictEqual(r.values, { 1: true, 2: '', 3: '', 4: '', 5: [] });
assert.ok(!(99 in r.values));

// valores de tipo equivocado o fuera de las opciones: se ignoran
r = applyDraft({ values: { 1: 'si', 2: { a: 1 }, 3: 5, 4: 'Q', 5: ['x', 'q', 3] } }, base, catalog);
assert.deepStrictEqual(r.values, { 1: false, 2: '', 3: '', 4: '', 5: ['x'] });

// campos desconocidos o de tipo equivocado en f
r = applyDraft({ f: { titulo: 5, desconocido: 'x', estado: ['a'] } }, base, catalog);
assert.strictEqual(r.f.titulo, 5);
assert.ok(!('desconocido' in r.f));
assert.strictEqual(r.f.estado, 'disponible');

// borrador nulo o basura: devuelve la base
assert.deepStrictEqual(applyDraft(null, base, catalog), base);
assert.deepStrictEqual(applyDraft('x', base, catalog), base);

// sucio: independiente del orden de claves
const a = snapshot({ titulo: '', estado: 'disponible' }, '', { 1: false, 2: '' });
const b = snapshot({ estado: 'disponible', titulo: '' }, '', { 2: '', 1: false });
assert.strictEqual(isDirty(a, b), false);
assert.strictEqual(isDirty(snapshot({ titulo: 'x', estado: 'disponible' }, '', { 1: false, 2: '' }), a), true);
assert.strictEqual(isDirty(snapshot({ titulo: '', estado: 'disponible' }, '', { 1: false, 2: '' }), a), false);
assert.strictEqual(isDirty(snapshot({ titulo: '', estado: 'disponible' }, '1,2', { 1: false, 2: '' }), a), true);
assert.strictEqual(isDirty(snapshot({ titulo: '', estado: 'disponible' }, '', { 1: false, 2: '', 5: ['x'] }), a), true);

console.log('borrador.test.js: ok');
