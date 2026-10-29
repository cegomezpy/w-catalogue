// Contraste de color según WCAG 2.x, para la vista previa en vivo de Ajustes. Es el mismo cálculo que
// src/settings/theme.cpp (que decide los colores de los documentos); los dos se comprueban con
// tests/fixtures/contraste.json, así que cualquier cambio aquí va también allí.
// Los colores son "#RRGGBB" y los resultados se devuelven en mayúsculas.
(function (root) {
  const LIGHT = '#FFFFFF';
  const DARK = '#1B1B1F';
  const BLACK = '#000000';
  const MIN_TEXT = 4.5; // texto normal
  const MIN_ACCENT = 3; // texto grande (títulos, precio, valores de datos)
  const SEARCH_STEPS = 16;

  function parseHex(hex) {
    if (typeof hex !== 'string' || !/^#[0-9a-fA-F]{6}$/.test(hex)) return [0, 0, 0];
    return [1, 3, 5].map((i) => parseInt(hex.substr(i, 2), 16));
  }

  function toHex(rgb) {
    return '#' + rgb.map((c) => c.toString(16).padStart(2, '0')).join('').toUpperCase();
  }

  function linear(channel) {
    const c = channel / 255;
    return c <= 0.04045 ? c / 12.92 : Math.pow((c + 0.055) / 1.055, 2.4);
  }

  function toHsl(rgb) {
    const r = rgb[0] / 255, g = rgb[1] / 255, b = rgb[2] / 255;
    const max = Math.max(r, g, b), min = Math.min(r, g, b), d = max - min, l = (max + min) / 2;
    if (d === 0) return { h: 0, s: 0, l };
    const s = d / (1 - Math.abs(2 * l - 1));
    let h;
    if (max === r) h = 60 * (((g - b) / d) % 6);
    else if (max === g) h = 60 * ((b - r) / d + 2);
    else h = 60 * ((r - g) / d + 4);
    if (h < 0) h += 360;
    return { h, s, l };
  }

  function fromHsl(h, s, l) {
    const c = (1 - Math.abs(2 * l - 1)) * s, hp = h / 60, x = c * (1 - Math.abs((hp % 2) - 1)), m = l - c / 2;
    let v;
    if (hp < 1) v = [c, x, 0];
    else if (hp < 2) v = [x, c, 0];
    else if (hp < 3) v = [0, c, x];
    else if (hp < 4) v = [0, x, c];
    else if (hp < 5) v = [x, 0, c];
    else v = [c, 0, x];
    return toHex(v.map((n) => Math.min(255, Math.max(0, Math.round((n + m) * 255)))));
  }

  function luminance(hex) {
    const rgb = parseHex(hex);
    return 0.2126 * linear(rgb[0]) + 0.7152 * linear(rgb[1]) + 0.0722 * linear(rgb[2]);
  }

  function contrast(a, b) {
    const la = luminance(a), lb = luminance(b);
    return (Math.max(la, lb) + 0.05) / (Math.min(la, lb) + 0.05);
  }

  // Color de texto legible sobre `background`: el de más contraste entre #FFFFFF y #1B1B1F o, si ninguno
  // llega a 4.5:1, #000000 (que en ese caso siempre llega).
  function onColor(background) {
    const light = contrast(background, LIGHT), dark = contrast(background, DARK);
    if (light >= dark) return light >= MIN_TEXT ? LIGHT : BLACK;
    return dark >= MIN_TEXT ? DARK : BLACK;
  }

  // Color con el que se escribe `accent` como texto grande sobre `background`: el propio acento si llega a
  // 3:1; si no, el mismo tono y saturación con la luminosidad más cercana a la original que llegue a 3:1.
  function accentText(accent, background) {
    const own = toHex(parseHex(accent));
    if (contrast(own, background) >= MIN_ACCENT) return own;
    // Con H y S fijos, la luminancia crece con L: la bisección busca el primer L que llega a 3:1 camino
    // del extremo (blanco o negro) que más contrasta con el fondo. Se evalúa el color ya redondeado.
    const hsl = toHsl(parseHex(own));
    const darkBackground = contrast(background, LIGHT) > contrast(background, BLACK);
    let fails = hsl.l, passes = darkBackground ? 1 : 0;
    for (let i = 0; i < SEARCH_STEPS; i++) {
      const mid = (fails + passes) / 2;
      if (contrast(fromHsl(hsl.h, hsl.s, mid), background) >= MIN_ACCENT) passes = mid;
      else fails = mid;
    }
    const adjusted = fromHsl(hsl.h, hsl.s, passes);
    return contrast(adjusted, background) >= MIN_ACCENT ? adjusted : onColor(background);
  }

  const api = { luminance, contrast, onColor, accentText };
  root.contraste = api;
  if (typeof module !== 'undefined' && module.exports) module.exports = api;
})(typeof window !== 'undefined' ? window : globalThis);
