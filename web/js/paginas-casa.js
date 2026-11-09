// Páginas de un catálogo de una casa: lógica pura del editor, sin red ni DOM.
//   Una página es {distribucion: id, fotos: [id, ...]}. Las funciones no modifican lo que reciben y devuelven la
//   lista nueva (o null si la operación no está permitida); la lista se guarda entera con PUT /documentos/{id}/paginas.
//   distribuciones: [{id, huecos}], las de GET /distribuciones.
(function (root) {
  function clone(pages) {
    return pages.map((p) => ({ distribucion: p.distribucion, fotos: p.fotos.slice(), pie: p.pie || '' }));
  }

  // De lo que se ve (paginas_efectivas del documento) a lo que se guarda.
  function fromEffective(effective) {
    return (effective || []).map((p) => ({ distribucion: p.distribucion, fotos: p.fotos.map((f) => f.id), pie: p.pie || '' }));
  }

  // Fotos en uso en todo el documento, salvo el hueco `except` ({page, slot}).
  function usedPhotos(pages, except) {
    const used = new Set();
    pages.forEach((p, i) => p.fotos.forEach((id, s) => {
      if (!except || except.page !== i || except.slot !== s) used.add(id);
    }));
    return used;
  }

  // Fotos de la casa (en su orden) que no están en ningún hueco.
  function freePhotos(pages, housePhotoIds) {
    const used = usedPhotos(pages);
    return housePhotoIds.filter((id) => !used.has(id));
  }

  // Nueva página al final: "Una foto" con la primera foto libre, o vacía si no quedan.
  function addPage(pages, housePhotoIds) {
    const next = clone(pages);
    const free = freePhotos(pages, housePhotoIds);
    next.push({ distribucion: 'una', fotos: free.length ? [free[0]] : [], pie: '' });
    return next;
  }

  // Una página "Una foto" por cada foto que aún no está en ningún hueco.
  function addPhotoPages(pages, housePhotoIds) {
    const free = freePhotos(pages, housePhotoIds);
    if (!free.length) return null;
    const next = clone(pages);
    free.forEach((id) => next.push({ distribucion: 'una', fotos: [id], pie: '' }));
    return next;
  }

  // Texto libre del pie de una página (no la ficha). Null si la página no existe o es la primera.
  function setFooter(pages, index, text) {
    if (index < 1 || index >= pages.length) return null;
    const next = clone(pages);
    next[index].pie = String(text == null ? '' : text);
    return next;
  }

  // Quita una página y libera sus fotos. Siempre queda al menos una: con una sola devuelve null.
  function removePage(pages, index) {
    if (pages.length <= 1 || index < 0 || index >= pages.length) return null;
    const next = clone(pages);
    next.splice(index, 1);
    return next;
  }

  // Mueve una página `delta` posiciones. La primera página es siempre la ficha: la que queda arriba la hace.
  function movePage(pages, index, delta) {
    const to = index + delta;
    if (index < 0 || index >= pages.length || to < 0 || to >= pages.length) return null;
    const next = clone(pages);
    const [item] = next.splice(index, 1);
    next.splice(to, 0, item);
    return next;
  }

  // Cambia la distribución de una página conservando las fotos que caben, en los primeros huecos.
  function setDistribution(pages, index, distribucionId, distribuciones) {
    const d = distribuciones.find((x) => x.id === distribucionId);
    if (!d || index < 0 || index >= pages.length) return null;
    const next = clone(pages);
    next[index].distribucion = d.id;
    next[index].fotos = next[index].fotos.slice(0, d.huecos);
    return next;
  }

  // Pone una foto en un hueco. Null si ya está en otro hueco del documento o si el hueco queda más allá del
  // siguiente al último con foto (los huecos se llenan en orden).
  function setSlot(pages, index, slot, photoId) {
    if (index < 0 || index >= pages.length || slot < 0 || slot > pages[index].fotos.length) return null;
    if (usedPhotos(pages, { page: index, slot }).has(photoId)) return null;
    const next = clone(pages);
    next[index].fotos[slot] = photoId;
    return next;
  }

  // Cuerpo de POST /documentos para el catálogo de una casa; null si no se ha elegido casa.
  function newDocumentPayload(houseId) {
    const id = Number(houseId);
    return Number.isInteger(id) && id > 0 ? { tipo: 'catalogo_casa', casa_id: id } : null;
  }

  // Texto de la página en el editor.
  function pageTitle(index) { return index === 0 ? 'Página 1 · ficha' : 'Página ' + (index + 1); }

  const api = { addPhotoPages, setFooter, fromEffective, usedPhotos, freePhotos, addPage, newDocumentPayload, removePage, movePage, setDistribution, setSlot, pageTitle };
  root.paginasCasa = api;
  if (typeof module !== 'undefined' && module.exports) module.exports = api;
})(typeof window !== 'undefined' ? window : globalThis);
