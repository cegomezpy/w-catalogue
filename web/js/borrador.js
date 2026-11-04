// Lógica pura del borrador del formulario de casa (sin DOM ni red), probada con Node.
//   snapshot(f, coordsText, values)       -> copia {f, coordsText, values} lista para guardar
//   applyDraft(datos, blankF, catalog)    -> {f, coordsText, values} saneado contra el formulario y el catálogo actuales
//   isDirty(current, baseline)            -> true si el formulario difiere del estado de partida
(function (root) {
  function clone(x) { return JSON.parse(JSON.stringify(x)); }

  // JSON con las claves ordenadas, para comparar sin depender del orden de inserción.
  function stable(x) {
    if (Array.isArray(x)) return '[' + x.map(stable).join(',') + ']';
    if (x && typeof x === 'object') {
      return '{' + Object.keys(x).sort().map((k) => JSON.stringify(k) + ':' + stable(x[k])).join(',') + '}';
    }
    return JSON.stringify(x === undefined ? null : x);
  }

  function snapshot(f, coordsText, values) {
    return { f: clone(f), coordsText: String(coordsText == null ? '' : coordsText), values: clone(values) };
  }

  function isDirty(current, baseline) {
    return stable(current) !== stable(baseline);
  }

  // Devuelve el valor saneado de una característica, o undefined si no encaja con su tipo actual.
  function cleanValue(c, v) {
    switch (c.tipo) {
      case 'bool':
        return typeof v === 'boolean' ? v : undefined;
      case 'multiopcion':
        if (!Array.isArray(v)) return undefined;
        return v.filter((o) => typeof o === 'string' && (c.opciones || []).includes(o));
      case 'opcion':
        return typeof v === 'string' && (v === '' || (c.opciones || []).includes(v)) ? v : undefined;
      case 'numero':
        if (typeof v === 'number' && isFinite(v)) return String(v);
        return typeof v === 'string' ? v : undefined;
      case 'texto':
        return typeof v === 'string' ? v : undefined;
      default:
        return undefined;
    }
  }

  // Superpone el borrador sobre el estado de partida. Ignora campos desconocidos, valores de tipo
  // equivocado y características que ya no existen o están desactivadas (no vienen en `catalog`).
  function applyDraft(datos, base, catalog) {
    const out = { f: clone(base.f), coordsText: base.coordsText, values: clone(base.values) };
    if (!datos || typeof datos !== 'object') return out;

    if (datos.f && typeof datos.f === 'object') {
      Object.keys(out.f).forEach((k) => {
        const v = datos.f[k];
        if (typeof v === 'string' || (typeof v === 'number' && isFinite(v))) out.f[k] = v;
      });
    }
    if (typeof datos.coordsText === 'string') out.coordsText = datos.coordsText;
    if (datos.values && typeof datos.values === 'object') {
      catalog.forEach((c) => {
        if (!Object.prototype.hasOwnProperty.call(datos.values, c.id)) return;
        const v = cleanValue(c, datos.values[c.id]);
        if (v !== undefined) out.values[c.id] = v;
      });
    }
    return out;
  }

  const api = { snapshot, applyDraft, isDirty };
  root.borrador = api;
  if (typeof module !== 'undefined' && module.exports) module.exports = api;
})(typeof window !== 'undefined' ? window : globalThis);
