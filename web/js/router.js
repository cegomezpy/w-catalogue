// Router por hash: #/inicio, #/casas, #/casas/nueva, #/casas/12, #/ajustes/caracteristicas...
// `current` es la sección (primer segmento) y `sub` el resto de la ruta.
(function () {
  const SECTIONS = [
    { id: 'inicio', title: 'Inicio' },
    { id: 'casas', title: 'Casas' },
    { id: 'documentos', title: 'Documentos' },
    { id: 'ajustes', title: 'Ajustes' },
  ];
  const DEFAULT = 'inicio';

  // Pura (se prueba con Node). Una ruta puede llevar `?volver=casas/nueva`: la ruta a la que
  // regresa el botón "Volver a la casa". Solo se admiten rutas internas de la sección casas.
  function parseHash(hash, sectionIds, fallback) {
    const raw = String(hash || '').replace(/^#\/?/, '');
    const q = raw.indexOf('?');
    const path = q === -1 ? raw : raw.slice(0, q);
    const query = q === -1 ? '' : raw.slice(q + 1);
    const parts = path.split('/').filter(Boolean);
    const id = sectionIds.includes(parts[0]) ? parts[0] : fallback;

    let volver = '';
    const m = /(?:^|&)volver=([^&]*)/.exec(query);
    if (m) {
      let v = '';
      try { v = decodeURIComponent(m[1]); } catch (e) { v = ''; }
      if (/^casas\/[A-Za-z0-9_-]+$/.test(v)) volver = v;
    }
    return { current: id, sub: parts[0] === id ? parts.slice(1).join('/') : '', volver };
  }

  function parse() {
    return parseHash(location.hash, SECTIONS.map((s) => s.id), DEFAULT);
  }

  if (typeof document === 'undefined') {
    module.exports = { parseHash };
    return;
  }

  document.addEventListener('alpine:init', () => {
    const initial = parse();
    Alpine.store('router', {
      sections: SECTIONS,
      current: initial.current,
      sub: initial.sub,
      volver: initial.volver,
      sync() {
        const r = parse();
        this.current = r.current;
        this.sub = r.sub;
        this.volver = r.volver;
      },
      go(path) {
        location.hash = '#/' + path;
      },
    });
    window.addEventListener('hashchange', () => Alpine.store('router').sync());
    if (!location.hash) location.hash = '#/' + DEFAULT;
  });

  // Recarga la hoja del tema (colores y fuentes) tras guardar ajustes o fuentes.
  window.reloadTheme = function () {
    const link = document.getElementById('tema-css');
    if (link) link.href = '/api/tema.css?v=' + Date.now();
  };

})();
