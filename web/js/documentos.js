// Documentos: lista, creación de flyers y catálogos, editor con vista previa por formato y panel Exportar.
(function () {
  const TIPOS = { flyer: 'Flyer', catalogo: 'Catálogo', catalogo_casa: 'Catálogo de una casa' };
  const MOTIVOS_PDF = {
    edge_no_encontrado: 'No se encontró Microsoft Edge en este equipo.',
    tiempo_agotado: 'Edge tardó demasiado en generar el PDF.',
    fallo_edge: 'Edge no pudo generar el PDF.',
  };

  function formatDate(iso) {
    const d = new Date(iso);
    return isNaN(d) ? '' : d.toLocaleDateString('es', { day: 'numeric', month: 'short', year: 'numeric' });
  }

  document.addEventListener('alpine:init', () => {
    Alpine.data('documentosPage', () => ({
      view: 'list', // list | editor
      // lista
      docs: [],
      houses: [],
      listLoaded: false,
      creating: null, // null | 'flyer' | 'catalogo' | 'catalogo_casa'
      newFlyerHouse: '',
      newSingleHouse: '',
      newCatTitle: '',
      newCatHouses: {},
      busy: false,
      // editor
      id: null,
      doc: null,
      form: { titulo: '', descripcion: '', casas: [] },
      errors: {},
      saving: false,
      dirty: false,
      confirmingDelete: false,
      addHouseId: '',
      housePhotos: [], // [{casa_id, titulo, fotos: [{id, url_min}]}]
      casaFotos: {}, // {casa_id: [fotos de la casa en su orden]}, para elegir la foto de cada hueco
      distribuciones: [], // [{id, nombre, huecos}]
      slotOpen: null, // null | {casa_id, slot}: hueco cuya tira de fotos está desplegada
      inherit: { titulo: '', descripcion: '' }, // lo que usa un flyer cuando deja vacío el título o la descripción
      formats: [],
      // vista previa
      previewFormat: '',
      previewKey: 0,
      previewScale: 1,
      previewPageIndex: 0, // página elegida; se conserva al refrescar y al cambiar de formato
      previewPages: { kinds: [], tops: [] },
      cutPages: [], // páginas de la vista previa con la descripción cortada
      previewNav: null, // ver previewPage (paginas.js); null si el documento tiene una sola página
      // exportación
      exportFormats: {},
      exporting: false,
      exportResult: null,

      tipos: TIPOS,
      date: formatDate,
      tipoLabel(t) { return TIPOS[t] || t; },

      // El router cambia: #/documentos o #/documentos/{id}
      route(current, sub) {
        if (current !== 'documentos') return;
        queueMicrotask(() => this.applyRoute(sub));
      },

      async applyRoute(sub) {
        if (!sub) {
          this.view = 'list';
          await this.loadList();
        } else if (/^\d+$/.test(sub)) {
          await this.openEditor(Number(sub));
        } else {
          window.location.hash = '#/documentos';
        }
      },

      // ---- lista y creación ----
      async loadList() {
        try {
          const [docs, houses] = await Promise.all([window.api.get('/documentos'), window.api.get('/casas')]);
          this.docs = docs;
          this.houses = houses;
          this.listLoaded = true;
        } catch (e) { /* notificado por api.js */ }
      },

      startCreate(kind) {
        this.creating = this.creating === kind ? null : kind;
        this.newFlyerHouse = this.houses.length ? String(this.houses[0].id) : '';
        this.newSingleHouse = this.newFlyerHouse;
        this.newCatTitle = '';
        this.newCatHouses = {};
        this.errors = {};
      },

      selectedNewHouses() {
        return this.houses.filter((h) => this.newCatHouses[h.id]).map((h) => h.id);
      },

      async createFlyer() {
        if (!this.newFlyerHouse) return;
        await this.createFlyerFor(Number(this.newFlyerHouse));
      },

      // también lo usa el botón "Crear flyer" del formulario de casa
      async createFlyerFor(houseId) {
        this.busy = true;
        try {
          const doc = await window.api.post('/documentos', { tipo: 'flyer', casa_id: houseId });
          window.notify('Flyer creado', 'ok');
          window.location.hash = '#/documentos/' + doc.id;
        } catch (e) { /* notificado */ } finally {
          this.busy = false;
        }
      },

      async createSingleHouse() {
        const payload = window.paginasCasa.newDocumentPayload(this.newSingleHouse);
        if (!payload) return;
        this.busy = true;
        try {
          const doc = await window.api.post('/documentos', payload);
          window.notify('Catálogo de una casa creado', 'ok');
          window.location.hash = '#/documentos/' + doc.id;
        } catch (e) { /* notificado */ } finally {
          this.busy = false;
        }
      },

      async createCatalog() {
        this.errors = {};
        const ids = this.selectedNewHouses();
        this.busy = true;
        try {
          const doc = await window.api.post('/documentos', {
            tipo: 'catalogo',
            titulo: this.newCatTitle,
            casas: ids.map((casa_id) => ({ casa_id })),
          }, { silent: true });
          window.notify('Catálogo creado', 'ok');
          window.location.hash = '#/documentos/' + doc.id;
        } catch (e) {
          if (e.fields && Object.keys(e.fields).length) this.errors = e.fields;
          else window.notify(e.message, 'error');
        } finally {
          this.busy = false;
        }
      },

      err(key) { return this.errors[key] || ''; },

      // ---- editor ----
      async openEditor(id) {
        this.view = 'editor';
        this.id = id;
        this.previewPageIndex = 0;
        this.previewNav = null;
        this.errors = {};
        this.confirmingDelete = false;
        this.exportResult = null;
        this.dirty = false;
        try {
          const [doc, formats, houses, distribuciones] = await Promise.all([
            window.api.get('/documentos/' + id),
            window.api.get('/formatos'),
            window.api.get('/casas'),
            window.api.get('/distribuciones'),
          ]);
          this.formats = formats;
          this.distribuciones = distribuciones;
          this.slotOpen = null;
          this.houses = houses;
          this.applyDoc(doc);
          if (!this.previewFormat || !formats.some((f) => f.id === this.previewFormat)) this.previewFormat = formats[0].id;
          const preferred = doc.formatos_preferidos || [];
          this.exportFormats = {};
          formats.forEach((f) => { this.exportFormats[f.id] = preferred.length ? preferred.includes(f.id) : true; });
          await this.loadHousePhotos();
          this.refreshPreview();
        } catch (e) {
          window.location.hash = '#/documentos';
        }
      },

      applyDoc(doc) {
        this.doc = doc;
        this.form = {
          titulo: doc.titulo == null ? '' : doc.titulo,
          descripcion: doc.descripcion == null ? '' : doc.descripcion,
          casas: doc.casas.map((c) => ({
            casa_id: c.casa_id,
            titulo: c.titulo,
            descripcion_corta: c.descripcion_corta == null ? '' : c.descripcion_corta,
            automatica: c.descripcion_corta_efectiva,
          })),
        };
        this.dirty = false;
      },

      isFlyer() { return this.doc && this.doc.tipo === 'flyer'; },
      isCatalog() { return this.doc && this.doc.tipo === 'catalogo'; },
      isSingleHouse() { return !!this.doc && this.doc.tipo === 'catalogo_casa'; },
      // el flyer y el catálogo de una casa heredan título y descripción de la casa
      inheritsText() { return this.isFlyer() || this.isSingleHouse(); },
      markDirty() { this.dirty = true; },

      payload() {
        const p = { titulo: this.form.titulo, descripcion: this.form.descripcion };
        if (this.isCatalog()) {
          p.casas = this.form.casas.map((c) => ({ casa_id: c.casa_id, descripcion_corta: c.descripcion_corta }));
        }
        return p;
      },

      async save() {
        this.errors = {};
        this.saving = true;
        try {
          const doc = await window.api.put('/documentos/' + this.id, this.payload(), { silent: true });
          this.applyDoc(doc);
          await this.loadHousePhotos();
          this.refreshPreview();
          window.notify('Documento guardado', 'ok');
        } catch (e) {
          if (e.fields && Object.keys(e.fields).length) {
            this.errors = e.fields;
            window.notify('Revise los campos marcados', 'error');
          } else {
            window.notify(e.message, 'error');
          }
        } finally {
          this.saving = false;
        }
      },

      async remove() {
        this.confirmingDelete = false;
        try {
          await window.api.del('/documentos/' + this.id);
          window.notify('Documento eliminado', 'ok');
          window.location.hash = '#/documentos';
        } catch (e) { /* notificado */ }
      },

      // ---- casas del catálogo ----
      availableHouses() {
        const used = new Set(this.form.casas.map((c) => c.casa_id));
        return this.houses.filter((h) => !used.has(h.id));
      },

      addHouse() {
        if (!this.addHouseId) return;
        const h = this.houses.find((x) => x.id === Number(this.addHouseId));
        if (!h) return;
        this.form.casas.push({ casa_id: h.id, titulo: h.titulo, descripcion_corta: '', automatica: '' });
        this.addHouseId = '';
        this.markDirty();
      },

      removeHouse(i) {
        this.form.casas.splice(i, 1);
        this.markDirty();
      },

      moveHouse(i, delta) {
        const j = i + delta;
        if (j < 0 || j >= this.form.casas.length) return;
        const [item] = this.form.casas.splice(i, 1);
        this.form.casas.splice(j, 0, item);
        this.markDirty();
      },

      // ---- portada ----
      async loadHousePhotos() {
        const all = {};
        if (this.isFlyer()) {
          this.housePhotos = [];
          try {
            const h = await window.api.get('/casas/' + this.doc.casas[0].casa_id, { silent: true });
            this.inherit = { titulo: h.titulo, descripcion: h.descripcion };
            all[this.doc.casas[0].casa_id] = h.fotos;
          } catch (e) { /* la casa pudo borrarse */ }
          this.casaFotos = all;
          return;
        }
        const out = [];
        for (const c of this.doc.casas) {
          try {
            const h = await window.api.get('/casas/' + c.casa_id, { silent: true });
            if (this.isSingleHouse()) {
              this.inherit = { titulo: h.titulo, descripcion: h.descripcion };
              this.houseBadges = h.badges || [];
            }
            all[c.casa_id] = h.fotos;
            if (h.fotos.length) out.push({ casa_id: c.casa_id, titulo: h.titulo, fotos: h.fotos });
          } catch (e) { /* la casa pudo borrarse */ }
        }
        this.housePhotos = out;
        this.casaFotos = all;
      },

      // ---- fotos de cada casa: distribución y foto de cada hueco ----
      casaDoc(casaId) { return this.doc ? this.doc.casas.find((c) => c.casa_id === casaId) : null; },
      distribucionNombre(id) {
        const d = this.distribuciones.find((x) => x.id === id);
        return d ? d.nombre : '';
      },
      effectiveIds(casaId) {
        const c = this.casaDoc(casaId);
        return c ? c.fotos_efectivas.fotos.map((p) => p.id) : [];
      },
      distribucionTexto(c) {
        const chosen = c.fotos_eleccion.distribucion;
        const eff = c.fotos_efectivas.distribucion;
        if (chosen === null) return 'Automática: ' + this.distribucionNombre(eff);
        if (chosen !== eff) return this.distribucionNombre(chosen) + ' necesita más fotos; se usa ' + this.distribucionNombre(eff);
        return this.distribucionNombre(chosen);
      },
      async saveHousePhotos(casaId, distribucion, fotos) {
        try {
          const doc = await window.api.put('/documentos/' + this.id + '/casas/' + casaId + '/fotos', { distribucion, fotos });
          this.doc = doc; // sin applyDoc: no se pisan los cambios sin guardar del formulario
          this.refreshPreview();
        } catch (e) { /* notificado por api.js */ }
      },
      async setDistribution(casaId, id) {
        const c = this.casaDoc(casaId);
        if (!c || c.fotos_eleccion.distribucion === id) return;
        this.slotOpen = null;
        if (id === null) return this.saveHousePhotos(casaId, null, []);
        const slots = this.distribuciones.find((d) => d.id === id).huecos;
        // al cambiar de esquema se conservan las fotos que ya se ven, en los primeros huecos
        return this.saveHousePhotos(casaId, id, this.effectiveIds(casaId).slice(0, slots));
      },
      toggleSlot(casaId, slot) {
        const same = this.slotOpen && this.slotOpen.casa_id === casaId && this.slotOpen.slot === slot;
        this.slotOpen = same ? null : { casa_id: casaId, slot };
      },
      slotIsOpen(casaId, slot) {
        return !!this.slotOpen && this.slotOpen.casa_id === casaId && this.slotOpen.slot === slot;
      },
      stripOpen(casaId) { return !!this.slotOpen && this.slotOpen.casa_id === casaId; },
      photoUsedElsewhere(casaId, photoId) {
        const ids = this.effectiveIds(casaId);
        return ids.includes(photoId) && ids[this.slotOpen.slot] !== photoId;
      },
      async choosePhoto(casaId, photoId) {
        if (!this.stripOpen(casaId) || this.photoUsedElsewhere(casaId, photoId)) return;
        const c = this.casaDoc(casaId);
        const ids = this.effectiveIds(casaId);
        ids[this.slotOpen.slot] = photoId;
        const dist = c.fotos_eleccion.distribucion !== null ? c.fotos_eleccion.distribucion : c.fotos_efectivas.distribucion;
        this.slotOpen = null;
        await this.saveHousePhotos(casaId, dist, ids);
      },

      // ---- páginas del catálogo de una casa ----
      // Lo que se ve de cada página: {tipo, distribucion, fotos: [{id, url_min}]}.
      pages() { return this.isSingleHouse() && this.doc.casas.length ? this.doc.casas[0].paginas_efectivas : []; },
      pageTitle(i) { return window.paginasCasa.pageTitle(i); },
      housePhotoIds() { return this.isSingleHouse() ? (this.casaFotos[this.doc.casas[0].casa_id] || []).map((f) => f.id) : []; },
      slotPageOpen: null, // null | {page, slot}: hueco cuya tira de fotos está desplegada

      // ---- modo de badges y reparto por páginas ----
      houseBadges: [], // badges de la casa del catálogo de una casa: [{caracteristica_id, texto, ...}]
      badgeModes() { return this.doc ? window.paginasCasa.badgeModes(this.doc.tipo) : []; },
      badgesMode() { return this.doc ? this.doc.badges_modo : 'todos'; },
      sharingBadges() { return this.isSingleHouse() && this.badgesMode() === 'repartir'; },
      async setBadgesMode(modo) {
        if (modo === this.badgesMode()) return;
        try {
          this.doc = await window.api.put('/documentos/' + this.id + '/badges', { modo }); // sin applyDoc
          this.refreshPreview();
        } catch (e) { /* notificado por api.js */ }
      },
      descriptionModes() { return window.paginasCasa.descriptionModes(); },
      descriptionMode() { return this.doc ? this.doc.descripcion_modo || 'acortar' : 'acortar'; },
      async setDescriptionMode(modo) {
        if (modo === this.descriptionMode()) return;
        try {
          this.doc = await window.api.put('/documentos/' + this.id + '/descripcion', { modo }); // sin applyDoc
          this.refreshPreview();
        } catch (e) { /* notificado por api.js */ }
      },
      cutMessage() { return window.paginasCasa.cutDescriptionMessage(this.cutPages, this.previewPages.kinds.length); },
      // páginas de la vista previa cuya descripción quedó cortada (las marca el script de encaje de la plantilla)
      readCutPages() {
        let cut = [];
        try {
          const doc = this.$refs.previewFrame.contentDocument;
          if (doc) cut = Array.from(doc.querySelectorAll('.pagina')).map((p, i) => (p.hasAttribute('data-descripcion-cortada') ? i : -1)).filter((i) => i >= 0);
        } catch (e) { /* sin documento todavía */ }
        this.cutPages = cut;
      },
      badgeOnPage(badgeId, i) { return window.paginasCasa.badgePage(this.currentPages(), badgeId) === i; },
      badgeElsewhere(badgeId, i) {
        const at = window.paginasCasa.badgePage(this.currentPages(), badgeId);
        return at !== i && at > 0 ? at + 1 : 0; // número de la otra página, o 0 si está en la portada
      },
      // pulsar un badge lo pone en la página; si ya estaba en ella, vuelve a la portada
      toggleBadge(badgeId, i) {
        const here = this.badgeOnPage(badgeId, i);
        return this.savePages(window.paginasCasa.assignBadge(this.currentPages(), badgeId, here ? 0 : i));
      },
      async savePages(next) {
        if (!next) return;
        try {
          this.doc = await window.api.put('/documentos/' + this.id + '/paginas', { paginas: next }); // sin applyDoc
          this.slotPageOpen = null;
          this.refreshPreview();
        } catch (e) { /* notificado por api.js */ }
      },
      currentPages() { return window.paginasCasa.fromEffective(this.pages()); },
      addPage() { return this.savePages(window.paginasCasa.addPage(this.currentPages(), this.housePhotoIds())); },
      removePage(i) {
        if (this.pages().length <= 1) return;
        return this.savePages(window.paginasCasa.removePage(this.currentPages(), i));
      },
      addPhotoPages() { return this.savePages(window.paginasCasa.addPhotoPages(this.currentPages(), this.housePhotoIds())); },
      freePhotoCount() { return window.paginasCasa.freePhotos(this.currentPages(), this.housePhotoIds()).length; },
      // el pie se guarda al salir del campo (change), no en cada tecla
      setFooter(i, text) { return this.savePages(window.paginasCasa.setFooter(this.currentPages(), i, text)); },
      movePage(i, delta) { return this.savePages(window.paginasCasa.movePage(this.currentPages(), i, delta)); },
      setPageDistribution(i, id) {
        return this.savePages(window.paginasCasa.setDistribution(this.currentPages(), i, id, this.distribuciones));
      },
      async autoPages() {
        try {
          this.doc = await window.api.put('/documentos/' + this.id + '/paginas', { automatica: true });
          this.slotPageOpen = null;
          this.refreshPreview();
        } catch (e) { /* notificado */ }
      },
      togglePageSlot(page, slot) {
        const same = this.slotPageOpen && this.slotPageOpen.page === page && this.slotPageOpen.slot === slot;
        this.slotPageOpen = same ? null : { page, slot };
      },
      pageSlotOpen(page, slot) { return !!this.slotPageOpen && this.slotPageOpen.page === page && this.slotPageOpen.slot === slot; },
      pageStripOpen(page) { return !!this.slotPageOpen && this.slotPageOpen.page === page; },
      photoTakenInPages(photoId) {
        const o = this.slotPageOpen;
        return !!o && window.paginasCasa.usedPhotos(this.currentPages(), o).has(photoId);
      },
      choosePageSlotPhoto(photoId) {
        const o = this.slotPageOpen;
        if (!o) return;
        return this.savePages(window.paginasCasa.setSlot(this.currentPages(), o.page, o.slot, photoId));
      },

      coverPhotoId() {
        return this.doc && this.doc.portada && this.doc.portada.origen === 'casa' ? this.doc.portada.foto_id : null;
      },

      async chooseCover(photoId) {
        try {
          const doc = await window.api.post('/documentos/' + this.id + '/portada', { foto_id: photoId });
          this.doc = doc;
          this.refreshPreview();
        } catch (e) { /* notificado */ }
      },

      async uploadCover(event) {
        const file = event.target.files[0];
        event.target.value = '';
        if (!file) return;
        const form = new FormData();
        form.append('archivo', file, file.name);
        this.busy = true;
        try {
          this.doc = await window.api.upload('/documentos/' + this.id + '/portada', form);
          window.notify('Portada actualizada', 'ok');
          this.refreshPreview();
        } catch (e) { /* notificado */ } finally {
          this.busy = false;
        }
      },

      // ---- vista previa ----
      format() { return this.formats.find((f) => f.id === this.previewFormat) || null; },

      previewUrl() {
        return this.id == null || !this.previewFormat ? 'about:blank' : '/render/' + this.id + '/' + this.previewFormat + '?v=' + this.previewKey;
      },

      refreshPreview() {
        this.previewKey = Date.now();
        this.$nextTick(() => this.fitPreview());
      },

      setPreviewFormat(id) {
        this.previewFormat = id;
        this.$nextTick(() => this.fitPreview());
      },

      // escala el iframe (que tiene el tamaño real del formato) para que quepa en el ancho disponible
      fitPreview() {
        const box = this.$refs.previewBox;
        const f = this.format();
        if (!box || !f) return;
        const maxHeight = Math.max(360, window.innerHeight - 220);
        this.previewScale = Math.min(1, box.clientWidth / f.ancho, maxHeight / f.alto);
      },

      // El iframe mide una página y no tiene scroll: al cargar se cuentan sus páginas y se lleva a la elegida.
      onPreviewLoad() {
        let pages = [];
        try {
          const doc = this.$refs.previewFrame.contentDocument;
          if (doc) pages = Array.from(doc.querySelectorAll('.pagina'));
        } catch (e) { /* about:blank u otro origen: sin páginas */ }
        this.previewPages = {
          kinds: pages.map((p) => (p.classList.contains('portada') ? 'portada' : p.classList.contains('casa-fotos') ? 'fotos' : 'casa')),
          tops: pages.map((p) => p.offsetTop),
        };
        this.showPreviewPage(this.previewPageIndex);
        this.readCutPages();
        // las fuentes que llegan tarde reencajan la página: se vuelve a mirar
        setTimeout(() => this.readCutPages(), 800);
      },

      showPreviewPage(index) {
        const nav = window.previewPage(this.previewPages.kinds, this.previewPages.tops, index, this.isSingleHouse());
        this.previewNav = nav;
        this.previewPageIndex = nav ? nav.index : 0;
        try {
          const win = this.$refs.previewFrame.contentWindow;
          if (win) win.scrollTo(0, nav ? nav.top : 0);
        } catch (e) { /* sin documento todavía */ }
      },

      previewFrameStyle() {
        const f = this.format();
        if (!f) return '';
        return 'width:' + f.ancho + 'px;height:' + f.alto + 'px;transform:scale(' + this.previewScale + ')';
      },

      previewBoxStyle() {
        const f = this.format();
        if (!f) return '';
        return 'width:' + Math.round(f.ancho * this.previewScale) + 'px;height:' + Math.round(f.alto * this.previewScale) + 'px';
      },

      // ---- exportación ----
      chosenFormats() { return this.formats.filter((f) => this.exportFormats[f.id]).map((f) => f.id); },

      async exportDocument() {
        const formatos = this.chosenFormats();
        if (!formatos.length) {
          window.notify('Elija al menos un formato', 'error');
          return;
        }
        if (this.dirty) {
          window.notify('Guarde los cambios antes de exportar', 'error');
          return;
        }
        this.exporting = true;
        this.exportResult = null;
        try {
          this.exportResult = await window.api.post('/documentos/' + this.id + '/exportar', { formatos });
          if (this.cutPages.length) window.notify(this.cutMessage(), 'error'); // avisa, pero no impide exportar
        } catch (e) { /* notificado: p. ej. exportación en curso */ } finally {
          this.exporting = false;
        }
      },

      pdfMotivo(f) { return MOTIVOS_PDF[f.pdf_motivo] || f.pdf_mensaje || 'No se pudo generar el PDF.'; },
      hasPdfFailure() { return !!this.exportResult && this.exportResult.formatos.some((f) => f.pdf_estado !== 'generado'); },

      async openPath(path) {
        try {
          await window.api.post('/sistema/abrir-ruta', { ruta: path });
        } catch (e) { /* notificado */ }
      },
    }));
  });
})();
