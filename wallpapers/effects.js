(() => {
  const palettes = {
    backgroundColor: [
      ['Xanh đêm', '#102650'], ['Xanh rừng', '#13372d'], ['Tím than', '#32214e'],
      ['Đỏ rượu', '#4f2634'], ['Xám than', '#23262c']
    ],
    particleColor: [
      ['Xanh lam', '#4db9ff'], ['Xanh lục', '#66ed95'], ['Vàng', '#ffe36b'],
      ['Cam', '#ff9b58'], ['Hồng', '#ff74c8'], ['Tím', '#b693ff'], ['Trắng', '#ffffff']
    ]
  };

  function normalizeColor(value) {
    const match = typeof value === 'string' && value.trim().match(/^#?([0-9a-f]{6})$/i);
    return match ? '#' + match[1].toLowerCase() : null;
  }

  function normalize(settings) {
    const number = (value, min, max, fallback) => Number.isFinite(value)
      ? Math.min(max, Math.max(min, value)) : fallback;
    return {
      backgroundColor: normalizeColor(settings?.backgroundColor),
      backgroundTransparency: number(settings?.backgroundTransparency, 0, 100, 0),
      particlesEnabled: settings?.particlesEnabled !== false,
      particleColor: normalizeColor(settings?.particleColor),
      particleCount: Math.round(number(settings?.particleCount, 1, 150, 45)),
      particleSize: number(settings?.particleSize, 1, 8, 2),
      particleSpeed: number(settings?.particleSpeed, 0, 90, 12),
      particleTransparency: number(settings?.particleTransparency, 0, 100, 65),
      particleGlow: number(settings?.particleGlow, 0, 100, 55),
      particleBlink: number(settings?.particleBlink, 0, 100, 55)
    };
  }

  function mount(controls, background, canvas, onChange) {
    const inputs = [...controls.querySelectorAll('[data-setting]')];
    const outputs = [...controls.querySelectorAll('[data-value]')];
    const particleControls = controls.querySelector('#particle-controls');
    const motion = matchMedia('(prefers-reduced-motion: reduce)');
    const context = canvas.getContext('2d');
    const particles = [];
    const glowTexture = document.createElement('canvas');
    glowTexture.width = glowTexture.height = 64;
    let glowColor = null;
    const units = {
      backgroundTransparency: '%',
      particleTransparency: '%',
      particleGlow: '%',
      particleBlink: '%',
      particleSize: ' px',
      particleSpeed: ' px/s'
    };
    const numberFormat = new Intl.NumberFormat('vi-VN');
    let settings = normalize();
    let color = '#8ccbff';
    let frame = null;
    let lastTime = null;
    let width = 1;
    let height = 1;
    const colorFields = [...controls.querySelectorAll('[data-color-setting]')].map(setupColorField);

    function setupColorField(field) {
      const key = field.dataset.colorSetting;
      const input = field.querySelector('input');
      const preview = field.querySelector('.effect-color-preview');
      const error = field.querySelector('[role="status"]');
      const choices = field.querySelector('.effect-swatches');
      const swatches = [['Theo bảng màu giao diện', null], ...palettes[key]].map(([label, value]) => {
        const button = document.createElement('button');
        button.type = 'button';
        button.className = 'effect-swatch';
        button.title = label;
        button.setAttribute('aria-label', label);
        button.addEventListener('click', () => update({ ...settings, [key]: value }));
        choices.append(button);
        return { button, value };
      });

      function applyInput(showError) {
        const value = normalizeColor(input.value);
        input.setAttribute('aria-invalid', showError && !value);
        error.hidden = !showError || Boolean(value);
        if (value && settings[key] !== value) update({ ...settings, [key]: value });
      }
      input.addEventListener('input', () => applyInput(false));
      input.addEventListener('change', () => applyInput(true));
      input.addEventListener('keydown', event => {
        if (event.key !== 'Enter') return;
        event.preventDefault();
        applyInput(true);
      });

      return {
        key,
        render(value, inherited) {
          const effective = value ?? inherited;
          input.value = effective;
          input.setAttribute('aria-invalid', 'false');
          error.hidden = true;
          preview.style.setProperty('--swatch', effective);
          for (const swatch of swatches) {
            swatch.button.style.setProperty('--swatch', swatch.value ?? inherited);
            swatch.button.setAttribute('aria-pressed', swatch.value === value);
          }
        }
      };
    }

    function updateGlowTexture() {
      if (!settings.particleGlow || glowColor === color) return;
      const textureContext = glowTexture.getContext('2d');
      const radius = glowTexture.width / 2;
      const gradient = textureContext.createRadialGradient(radius, radius, 0, radius, radius, radius);
      gradient.addColorStop(0, color + 'e0');
      gradient.addColorStop(.25, color + 'a0');
      gradient.addColorStop(.55, color + '45');
      gradient.addColorStop(1, color + '00');
      textureContext.clearRect(0, 0, glowTexture.width, glowTexture.height);
      textureContext.fillStyle = gradient;
      textureContext.fillRect(0, 0, glowTexture.width, glowTexture.height);
      glowColor = color;
    }

    function draw(time) {
      frame = null;
      context.clearRect(0, 0, width, height);
      if (!settings.particlesEnabled || settings.particleTransparency === 100) return;

      const moving = settings.particleSpeed > 0 && !motion.matches;
      const blink = motion.matches ? 0 : settings.particleBlink / 100;
      const glow = settings.particleGlow / 100;
      const opacity = 1 - settings.particleTransparency / 100;
      const distance = moving && lastTime !== null
        ? Math.min((time - lastTime) / 1000, .05) * settings.particleSpeed : 0;
      lastTime = time;
      context.fillStyle = color;
      for (const particle of particles) {
        const x = particle.x + particle.vx * distance / width;
        const y = particle.y + particle.vy * distance / height;
        particle.x = x - Math.floor(x);
        particle.y = y - Math.floor(y);
        const centerX = particle.x * width;
        const centerY = particle.y * height;
        const radius = particle.scale * settings.particleSize;
        const brightness = blink
          ? 1 - blink * (.5 - .5 * Math.sin(time / 1000 * particle.frequency + particle.phase)) : 1;
        const alpha = opacity * brightness;
        if (glow) {
          const halo = radius * (2.4 + 2.4 * glow);
          context.globalAlpha = alpha * glow;
          context.drawImage(glowTexture, centerX - halo, centerY - halo, halo * 2, halo * 2);
        }
        context.globalAlpha = alpha;
        context.beginPath();
        context.arc(centerX, centerY, radius, 0, Math.PI * 2);
        context.fill();
      }
      if (moving || blink) frame = requestAnimationFrame(draw);
    }

    function redraw() {
      if (frame !== null) cancelAnimationFrame(frame);
      lastTime = null;
      draw(performance.now());
    }

    function resize() {
      width = Math.max(1, canvas.clientWidth);
      height = Math.max(1, canvas.clientHeight);
      const scale = Math.min(window.devicePixelRatio || 1, 2);
      canvas.width = Math.ceil(width * scale);
      canvas.height = Math.ceil(height * scale);
      context.setTransform(scale, 0, 0, scale, 0, 0);
      redraw();
    }

    function render(values) {
      settings = normalize(values);
      const palette = getComputedStyle(document.documentElement);
      const inherited = {
        backgroundColor: palette.getPropertyValue('--background').trim(),
        particleColor: palette.getPropertyValue('--particle-color').trim()
      };
      color = settings.particleColor ?? inherited.particleColor;
      for (const field of colorFields) field.render(settings[field.key], inherited[field.key]);
      for (const input of inputs) {
        const value = settings[input.dataset.setting];
        if (input.type === 'checkbox') input.checked = value;
        else input.value = value;
      }
      for (const output of outputs) {
        const key = output.dataset.value;
        output.value = numberFormat.format(settings[key]) + (units[key] ?? '');
      }
      particleControls.hidden = !settings.particlesEnabled;
      background.style.opacity = 1 - settings.backgroundTransparency / 100;
      if (settings.backgroundColor) {
        background.style.setProperty('--effect-color', settings.backgroundColor);
        background.style.setProperty('--effect-glow', `color-mix(in srgb, ${settings.backgroundColor}, white 14%)`);
      } else {
        background.style.removeProperty('--effect-color');
        background.style.removeProperty('--effect-glow');
      }

      if (!context) return;
      updateGlowTexture();
      particles.length = Math.min(particles.length, settings.particleCount);
      while (particles.length < settings.particleCount) {
        const angle = Math.random() * Math.PI * 2;
        particles.push({
          x: Math.random(), y: Math.random(),
          vx: Math.cos(angle), vy: Math.sin(angle),
          scale: .375 + Math.random() * .875,
          phase: Math.random() * Math.PI * 2,
          frequency: Math.PI * 2 / (1.6 + Math.random() * 2)
        });
      }
      redraw();
    }

    function update(values) {
      render(values);
      onChange(settings);
    }

    for (const input of inputs) {
      input.addEventListener('input', () => {
        let value = input.value;
        if (input.type === 'checkbox') value = input.checked;
        if (input.type === 'range') value = input.valueAsNumber;
        update({ ...settings, [input.dataset.setting]: value });
      });
    }
    controls.querySelector('#reset-effects').addEventListener('click', () => update());

    if (context) {
      window.addEventListener('resize', resize);
      motion.addEventListener('change', redraw);
      resize();
    }

    return { render };
  }

  window.WallpaperEffects = Object.freeze({ normalize, mount });
})();
