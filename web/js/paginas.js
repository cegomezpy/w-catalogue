// Páginas de la vista previa de un documento: qué página se puede mostrar, su texto y dónde está.
//   kinds: tipo de cada página en orden ('portada' | 'casa'); tops: su posición vertical en el iframe (offsetTop).
//   requested: índice de la página pedida (puede quedar fuera de rango tras refrescar o cambiar de documento).
// Devuelve null si hay una página o ninguna (no hace falta selector), o
//   {index, top, label, hasPrev, hasNext}, con la página ajustada al rango y el texto "Portada" o "Casa n / N",
//   la misma numeración que la cabecera de cada página del catálogo.
(function (root) {
  function previewPage(kinds, tops, requested) {
    if (!Array.isArray(kinds) || kinds.length < 2) return null;
    const last = kinds.length - 1;
    const index = Math.min(last, Math.max(0, Math.floor(Number(requested)) || 0));
    const houses = kinds.filter((k) => k === 'casa').length;
    const houseNumber = kinds.slice(0, index + 1).filter((k) => k === 'casa').length;
    const label = kinds[index] === 'portada' ? 'Portada' : 'Casa ' + houseNumber + ' / ' + houses;
    const top = Array.isArray(tops) && Number.isFinite(tops[index]) ? tops[index] : 0;
    return { index, top, label, hasPrev: index > 0, hasNext: index < last };
  }

  root.previewPage = previewPage;
  if (typeof module !== 'undefined' && module.exports) module.exports = { previewPage };
})(typeof window !== 'undefined' ? window : globalThis);
