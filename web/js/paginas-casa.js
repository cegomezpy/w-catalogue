// Páginas de un catálogo de una casa: lógica pura del editor, sin red ni DOM.
//   Una página es {distribucion: id, fotos: [id, ...], pie, badges: [id de característica]}. Las funciones no modifican lo que reciben y devuelven la
//   lista nueva (o null si la operación no está permitida); la lista se guarda entera con PUT /documentos/{id}/paginas.
//   distribuciones: [{id, huecos}], las de GET /distribuciones.
(function (root) {
  function clone(pages) {
    return pages.map((p) => ({ distribucion: p.distribucion, fotos: p.fotos.slice(), pie: p.pie || '', badges: (p.badges || []).slice() }));
  }

  // De lo que se ve (paginas_efectivas del documento) a lo que se guarda.
  function fromEffective(effective) {
    return (effective || []).map((p) => ({ distribucion: p.distribucion, fotos: p.fotos.map((f) => f.id), pie: p.pie || '', badges: (p.badges || []).slice() }));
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
    next.push({ distribucion: 'una', fotos: free.length ? [free[0]] : [], pie: '', badges: [] });
    return next;
  }

  // Una página "Una foto" por cada foto que aún no está en ningún hueco.
  function addPhotoPages(pages, housePhotoIds) {
    const free = freePhotos(pages, housePhotoIds);
    if (!free.length) return null;
    const next = clone(pages);
    free.forEach((id) => next.push({ distribucion: 'una', fotos: [id], pie: '', badges: [] }));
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

  // Modos de badges que admite cada tipo de documento (el primero es el de por defecto).
  const MODES = {
    todos: { id: 'todos', nombre: 'Todos', ayuda: 'Se muestran todos los badges, sin "+N".' },
    recortar: { id: 'recortar', nombre: 'Recortar', ayuda: 'Solo los que caben según el formato; el resto, como "+N".' },
    repartir: { id: 'repartir', nombre: 'Repartir por páginas', ayuda: 'Eliges qué badges van en cada página; los demás quedan en la portada.' },
  };
  function badgeModes(tipo) { return [MODES.todos, tipo === 'catalogo_casa' ? MODES.repartir : MODES.recortar]; }

  // Modos de descripción larga (el primero es el de por defecto).
  const DESC_MODES = [
    { id: 'acortar', nombre: 'Acortar', ayuda: 'Si no cabe, la descripción se corta con "…".' },
    { id: 'achicar-foto', nombre: 'Achicar foto', ayuda: 'La foto se hace más pequeña (hasta el 35 % de la página) para que quepa la descripción.' },
    { id: 'avisar', nombre: 'Avisar', ayuda: 'Se corta con "…" y se muestra una alerta para que edites el texto.' },
  ];
  function descriptionModes() { return DESC_MODES; }

  // Texto de la alerta para las páginas (índices desde 0) con la descripción cortada; '' si no hay ninguna.
  function cutDescriptionMessage(indices, total) {
    if (!indices || !indices.length) return '';
    const where = total > 1 ? (indices.length === 1 ? 'la página ' : 'las páginas ') + indices.map((i) => i + 1).join(', ') : 'la página';
    return 'La descripción no cabe y se corta con "…" en ' + where + '. Acórtala o elige «Achicar foto».';
  }

  // Página (índice) donde sale un badge: la que lo tiene asignado, o 0 (la portada) si ninguna.
  function badgePage(pages, badgeId) {
    const i = pages.findIndex((p, k) => k > 0 && (p.badges || []).includes(badgeId));
    return i < 0 ? 0 : i;
  }

  // Pone un badge en la página `index` (>= 1) o lo devuelve a la portada (index 0). Un badge está en una sola
  // página: se quita de donde estuviera. Null si la página no existe.
  function assignBadge(pages, badgeId, index) {
    if (!Number.isInteger(index) || index < 0 || index >= pages.length) return null;
    const next = clone(pages);
    next.forEach((p) => { p.badges = p.badges.filter((b) => b !== badgeId); });
    if (index > 0) next[index].badges.push(badgeId);
    return next;
  }

  // Cuerpo de POST /documentos para el catálogo de una casa; null si no se ha elegido casa.
  function newDocumentPayload(houseId) {
    const id = Number(houseId);
    return Number.isInteger(id) && id > 0 ? { tipo: 'catalogo_casa', casa_id: id } : null;
  }

  // Texto de la página en el editor.
  function pageTitle(index) { return index === 0 ? 'Página 1 · ficha' : 'Página ' + (index + 1); }

  const api = { descriptionModes, cutDescriptionMessage, badgeModes, badgePage, assignBadge, addPhotoPages, setFooter, fromEffective, usedPhotos, freePhotos, addPage, newDocumentPayload, removePage, movePage, setDistribution, setSlot, pageTitle };
  root.paginasCasa = api;
  if (typeof module !== 'undefined' && module.exports) module.exports = api;
})(typeof window !== 'undefined' ? window : globalThis);
