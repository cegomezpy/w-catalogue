// Páginas de la vista previa de un documento: qué página se puede mostrar, su texto y dónde está.
//   kinds: tipo de cada página en orden ('portada' | 'casa' | 'fotos'); tops: su posición vertical en el iframe (offsetTop).
//   requested: índice de la página pedida (puede quedar fuera de rango tras refrescar o cambiar de documento).
// Devuelve null si hay una página o ninguna (no hace falta selector), o
//   {index, top, label, hasPrev, hasNext}, con la página ajustada al rango y el texto "Portada" o "Casa n / N",
//   la misma numeración que la cabecera de cada página del catálogo. En un catálogo de una casa (`single`) las
//   páginas de la casa se numeran "Página n de N", sin contar la portada.
(function (root) {
  function previewPage(kinds, tops, requested, single) {
    if (!Array.isArray(kinds) || kinds.length < 2) return null;
    const last = kinds.length - 1;
    const index = Math.min(last, Math.max(0, Math.floor(Number(requested)) || 0));
    const houses = kinds.filter((k) => k !== 'portada').length;
    const houseNumber = kinds.slice(0, index + 1).filter((k) => k !== 'portada').length;
    const label = kinds[index] === 'portada' ? 'Portada'
      : single ? 'Página ' + houseNumber + ' de ' + houses : 'Casa ' + houseNumber + ' / ' + houses;
    const top = Array.isArray(tops) && Number.isFinite(tops[index]) ? tops[index] : 0;
    return { index, top, label, hasPrev: index > 0, hasNext: index < last };
  }

  root.previewPage = previewPage;
  if (typeof module !== 'undefined' && module.exports) module.exports = { previewPage };
})(typeof window !== 'undefined' ? window : globalThis);
