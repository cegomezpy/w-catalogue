// Lista de casas y formulario (secciones Básico, Fotos, Precio, Distribución, Ubicación y Características).
(function () {
  const ESTADOS = { disponible: 'Disponible', reservada: 'Reservada', vendida: 'Vendida', alquilada: 'Alquilada' };
  const CATEGORIAS = { servicios: 'Servicios', espacios: 'Espacios', condicion: 'Condición', otra: 'Otras' };
  const CAMPOS_TEXTO = ['titulo', 'descripcion', 'operacion', 'estado', 'precio', 'moneda', 'sin_precio',
    'cuartos', 'banos', 'comedores_independientes', 'niveles', 'area_construida_m2', 'area_terreno_m2',
    'direccion', 'barrio', 'municipio', 'provincia'];

  function blankForm(currency) {
    const f = {};
    CAMPOS_TEXTO.forEach((k) => { f[k] = ''; });
    f.estado = 'disponible';
    f.sin_precio = 'consultar';
    f.moneda = currency || 'USD';
    return f;
  }

  function formatPrice(h) {
    if (h.precio == null) return h.sin_precio === 'consultar' ? 'Consultar' : '—';
    try {
      return new Intl.NumberFormat('es', { style: 'currency', currency: h.moneda || 'USD' }).format(h.precio);
    } catch (e) {
      return h.precio + ' ' + (h.moneda || '');
    }
  }

  function formatDate(iso) {
    const d = new Date(iso);
    return isNaN(d) ? '' : d.toLocaleDateString('es', { day: 'numeric', month: 'short', year: 'numeric' });
  }

  document.addEventListener('alpine:init', () => {
    Alpine.data('casasPage', () => ({
      ...window.fotosMixin(),
      estados: ESTADOS,
      categorias: CATEGORIAS,
      view: 'list', // list | form
      // lista
      houses: [],
      drafts: [], // borradores sin guardar: [{clave, titulo, modificado}]
      q: '',
      estadoFiltro: '',
      loading: false,
      searchTimer: null,
      listLoaded: false,
      // formulario
      id: null,
      f: blankForm(),
      coordsText: '',
      coordsError: '',
      catalog: [],
      values: {},
      badges: [],
      errors: {},
      saving: false,
      confirmingDelete: false,
      docsAffected: [], // documentos que usan la casa: [{id, tipo, titulo, efecto}]
      defaultCurrency: 'USD',
      badgeTimer: null,
      // borrador del formulario (se guarda en el servidor; ver web/js/borrador.js)
      draftTimer: null,
      draftChain: Promise.resolve(), // serializa las peticiones de borrador para que no se crucen
      draftReady: false, // true cuando el formulario ya está cargado y sus cambios cuentan
      draftExists: false, // hay un borrador en el servidor
      draftRestored: false, // se muestra la franja "Borrador recuperado"
      draftPristine: null, // estado de partida (lo guardado, o vacío en una casa nueva)
      draftSynced: null, // último estado que coincide con el servidor

      init() {
        const changed = () => this.formChanged();
        this.$watch('f', changed);
        this.$watch('coordsText', changed);
        this.$watch('values', changed);
        // respaldo: salir del formulario por cualquier ruta (el router ya cambió de ruta, pero el
        // formulario sigue intacto hasta el siguiente microtask)
        window.addEventListener('hashchange', () => {
          if (this.view === 'form') this.flushDraft(true);
          this.draftReady = false;
        });
        window.addEventListener('beforeunload', () => {
          if (this.view === 'form') this.flushDraft(true);
        });
      },

      // El router cambia: #/casas, #/casas/nueva o #/casas/{id}
      route(current, sub) {
        if (current !== 'casas') return;
        queueMicrotask(() => this.applyRoute(sub));
      },

      async applyRoute(sub) {
        if (!sub) {
          this.view = 'list';
          await this.loadList();
        } else if (sub === 'nueva') {
          await this.openForm(null);
        } else if (/^\d+$/.test(sub)) {
          await this.openForm(Number(sub));
        } else {
          window.location.hash = '#/casas';
        }
      },

      // ---- lista ----
      async loadList() {
        this.loading = true;
        try {
          const params = new URLSearchParams();
          if (this.q.trim()) params.set('q', this.q.trim());
          if (this.estadoFiltro) params.set('estado', this.estadoFiltro);
          const qs = params.toString();
          this.houses = await window.api.get('/casas' + (qs ? '?' + qs : ''));
          try {
            this.drafts = await window.api.get('/casas/borradores', { silent: true });
          } catch (e) { this.drafts = []; }
          this.listLoaded = true;
        } catch (e) { /* notificado por api.js */ } finally {
          this.loading = false;
        }
      },

      searchChanged() {
        clearTimeout(this.searchTimer);
        this.searchTimer = setTimeout(() => this.loadList(), 250); // debounce
      },

      draftHref(d) { return '#/casas/' + (d.clave === 'nueva' ? 'nueva' : d.clave.slice(5)); },
      draftLabel(d) {
        const t = (d.titulo || '').trim() || 'Sin título';
        return d.clave === 'nueva' ? t + ' (casa nueva)' : t + ' (cambios en una casa existente)';
      },
      draftWhen(d) { return 'Modificado ' + formatDate(d.modificado); },
      async removeDraft(d) {
        try {
          await window.api.del('/casas/borrador/' + d.clave);
          this.drafts = this.drafts.filter((x) => x.clave !== d.clave);
        } catch (e) { /* notificado */ }
      },

      price: formatPrice,
      date: formatDate,
      estadoLabel(e) { return ESTADOS[e] || e; },
      place(h) { return [h.barrio, h.municipio].filter(Boolean).join(', '); },

      // ---- formulario ----
      async openForm(id) {
        this.view = 'form';
        this.draftReady = false;
        clearTimeout(this.draftTimer);
        this.draftRestored = false;
        this.draftExists = false;
        this.id = id;
        this.errors = {};
        this.confirmingDelete = false;
        this.coordsError = '';
        const [settings, features] = await Promise.all([
          window.api.get('/ajustes'),
          window.api.get('/caracteristicas?activas=1'),
        ]);
        this.defaultCurrency = settings.general.moneda || 'USD';
        this.catalog = features;
        // las opciones de los selectores se dibujan antes de asignarles valor (si no, el select no lo muestra)
        await this.$nextTick();
        await this.$nextTick();
        this.f = blankForm(this.defaultCurrency);
        this.coordsText = '';
        this.values = {};
        features.forEach((c) => { this.values[c.id] = this.emptyValue(c); });
        this.badges = [];
        this.setPhotos([]);

        if (id != null) {
          try {
            const h = await window.api.get('/casas/' + id);
            CAMPOS_TEXTO.forEach((k) => { this.f[k] = h[k] == null ? '' : h[k]; });
            if (h.precio == null) this.f.moneda = this.defaultCurrency;
            this.coordsText = window.formatCoordinates(h.lat, h.lon);
            h.caracteristicas.forEach((c) => {
              if (c.caracteristica_id in this.values) this.values[c.caracteristica_id] = this.fromApi(c.caracteristica_id, c.valor);
            });
            this.badges = h.badges;
            this.setPhotos(h.fotos);
          } catch (e) {
            window.location.hash = '#/casas';
            return;
          }
        }
        await this.restoreDraft();
        this.refreshBadges();
        // las asignaciones anteriores disparan observadores; se espera a que terminen antes de contar cambios
        await this.$nextTick();
        await this.$nextTick();
        this.draftReady = true;
      },

      // ---- borrador ----
      draftKey() { return this.id == null ? 'nueva' : 'casa:' + this.id; },

      currentSnapshot() { return window.borrador.snapshot(this.f, this.coordsText, this.values); },

      // Superpone el borrador vigente (si lo hay) sobre lo recién cargado.
      async restoreDraft() {
        const base = this.currentSnapshot();
        this.draftPristine = base;
        this.draftSynced = base;
        let draft = null;
        try {
          draft = await window.api.get('/casas/borrador/' + this.draftKey(), { silent: true });
        } catch (e) { /* 404 = sin borrador; cualquier otro fallo también deja el formulario normal */ }
        if (!draft || !draft.datos) return;
        const merged = window.borrador.applyDraft(draft.datos, base, this.catalog);
        this.f = merged.f;
        this.coordsText = merged.coordsText;
        this.values = merged.values;
        this.draftSynced = window.borrador.snapshot(merged.f, merged.coordsText, merged.values);
        this.draftExists = true;
        this.draftRestored = true;
        this.badges = [];
      },

      // Cambios en el formulario: programa el guardado del borrador (600 ms tras el último)
      formChanged() {
        if (!this.draftReady || this.saving || this.view !== 'form') return;
        if (!window.borrador.isDirty(this.currentSnapshot(), this.draftSynced)) {
          clearTimeout(this.draftTimer);
          return;
        }
        clearTimeout(this.draftTimer);
        this.draftTimer = setTimeout(() => this.flushDraft(false), 600);
      },

      // Guarda ya el borrador pendiente (si lo hay). Abrir y salir sin tocar nada no hace ninguna petición.
      flushDraft(keepalive) {
        clearTimeout(this.draftTimer);
        if (!this.draftReady || this.saving) return this.draftChain;
        const cur = this.currentSnapshot();
        if (!window.borrador.isDirty(cur, this.draftSynced)) return this.draftChain;
        const key = this.draftKey();
        const previous = this.draftSynced;
        const backToPristine = !window.borrador.isDirty(cur, this.draftPristine);
        // si volvió al estado de partida, el borrador sobra
        const send = backToPristine
          ? (this.draftExists ? () => window.api.del('/casas/borrador/' + key, { silent: true, keepalive }) : null)
          : () => window.api.put('/casas/borrador/' + key, { datos: cur }, { silent: true, keepalive });
        this.draftSynced = cur;
        if (!send) return this.draftChain;
        this.draftExists = !backToPristine;
        this.draftChain = this.draftChain.then(send).catch(() => { this.draftSynced = previous; });
        return this.draftChain;
      },

      async discardDraft() {
        clearTimeout(this.draftTimer);
        this.draftReady = false;
        const key = this.draftKey();
        await this.draftChain;
        try { await window.api.del('/casas/borrador/' + key, { silent: true }); } catch (e) { /* caduca solo */ }
        await this.openForm(this.id);
        window.notify('Borrador descartado', 'ok');
      },

      emptyValue(c) {
        if (c.tipo === 'bool') return false;
        if (c.tipo === 'multiopcion') return [];
        return '';
      },

      fromApi(id, v) {
        const c = this.catalog.find((x) => x.id === id);
        if (c.tipo === 'numero') return String(v);
        return v;
      },

      // Cambios en las coordenadas pegadas: se interpretan al salir del campo
      parseCoords() {
        this.coordsError = '';
        const text = this.coordsText.trim();
        if (!text) return;
        const c = window.parseCoordinates(text);
        if (!c) {
          this.coordsError = 'No se reconocen las coordenadas. Use "lat, lon" (por ejemplo 23.1136, -82.3666) o pegue un enlace de Google Maps.';
          return;
        }
        this.coordsText = window.formatCoordinates(c.lat, c.lon);
      },

      byCategory() {
        const groups = [];
        Object.keys(CATEGORIAS).forEach((cat) => {
          const items = this.catalog.filter((c) => c.categoria === cat);
          if (items.length) groups.push({ key: cat, label: CATEGORIAS[cat], items });
        });
        return groups;
      },

      toggleMulti(id, option) {
        const arr = this.values[id];
        const i = arr.indexOf(option);
        if (i === -1) arr.push(option);
        else arr.splice(i, 1);
        this.refreshBadges();
      },

      // valores informados, en el formato de la API (lo vacío se omite)
      featurePayload() {
        const out = [];
        this.catalog.forEach((c) => {
          const v = this.values[c.id];
          if (c.tipo === 'bool') { if (v) out.push({ caracteristica_id: c.id, valor: true }); return; }
          if (c.tipo === 'multiopcion') { if (v.length) out.push({ caracteristica_id: c.id, valor: v }); return; }
          if (String(v).trim() !== '') out.push({ caracteristica_id: c.id, valor: v });
        });
        return out;
      },

      refreshBadges() {
        clearTimeout(this.badgeTimer);
        this.badgeTimer = setTimeout(async () => {
          try {
            const res = await window.api.post('/casas/previsualizar-badges', { caracteristicas: this.featurePayload() }, { silent: true });
            this.badges = res.badges;
            delete this.errors['preview'];
          } catch (e) {
            this.badges = []; // un valor a medias (p. ej. un número inválido) no muestra vista previa
          }
        }, 200);
      },

      err(key) { return this.errors[key] || ''; },

      buildPayload() {
        const p = {};
        CAMPOS_TEXTO.forEach((k) => { p[k] = this.f[k]; });
        const c = window.parseCoordinates(this.coordsText);
        p.lat = c ? c.lat : null;
        p.lon = c ? c.lon : null;
        p.caracteristicas = this.featurePayload();
        return p;
      },

      async save() {
        this.errors = {};
        if (this.coordsText.trim() && !window.parseCoordinates(this.coordsText)) {
          this.parseCoords();
          this.errors = { coordenadas: this.coordsError };
          window.notify('Revise los campos marcados', 'error');
          return;
        }
        clearTimeout(this.draftTimer);
        this.saving = true;
        await this.draftChain; // que un guardado de borrador en curso no llegue después del guardado
        try {
          const payload = this.buildPayload();
          if (this.id == null) await window.api.post('/casas', payload, { silent: true });
          else await window.api.put('/casas/' + this.id, payload, { silent: true });
          this.draftReady = false;
          this.draftExists = false;
          window.notify('Casa guardada', 'ok');
          window.location.hash = '#/casas';
        } catch (e) {
          if (e.fields && Object.keys(e.fields).length) {
            this.errors = e.fields;
            window.notify('Revise los campos marcados', 'error');
          } else {
            window.notify(e.message, 'error');
          }
        } finally {
          this.saving = false;
          this.formChanged(); // lo editado durante el guardado fallido también cuenta
        }
      },

      // Antes de confirmar, se avisa qué documentos usan la casa (los flyers se eliminan; de los catálogos se quita)
      async askDelete() {
        this.docsAffected = [];
        try {
          this.docsAffected = await window.api.get('/casas/' + this.id + '/documentos', { silent: true });
        } catch (e) { /* sin aviso: la eliminación sigue siendo posible */ }
        this.confirmingDelete = true;
      },

      async createFlyer() {
        try {
          const doc = await window.api.post('/documentos', { tipo: 'flyer', casa_id: this.id });
          window.notify('Flyer creado', 'ok');
          window.location.hash = '#/documentos/' + doc.id;
        } catch (e) { /* notificado */ }
      },

      async createSingleHouseCatalog() {
        try {
          const doc = await window.api.post('/documentos', window.paginasCasa.newDocumentPayload(this.id));
          window.notify('Catálogo de una casa creado', 'ok');
          window.location.hash = '#/documentos/' + doc.id;
        } catch (e) { /* notificado */ }
      },

      async remove() {
        this.confirmingDelete = false;
        clearTimeout(this.draftTimer);
        await this.draftChain;
        try {
          await window.api.del('/casas/' + this.id);
          this.draftReady = false; // la casa ya no existe: nada que guardar al salir
          this.draftExists = false;
          window.notify('Casa eliminada', 'ok');
          window.location.hash = '#/casas';
        } catch (e) { /* notificado */ }
      },
    }));
  });
})();
