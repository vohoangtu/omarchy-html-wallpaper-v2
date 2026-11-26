(() => {
  const definitions = new Map();

  function register({ id, label, mount, className }) {
    if (typeof id !== 'string' || !/^[a-z][a-z0-9-]*$/.test(id) ||
        typeof label !== 'string' || !label.trim() || typeof mount !== 'function' ||
        (className && !/^[a-z][a-z0-9-]*$/.test(className))) {
      console.warn('Invalid wallpaper widget:', id);
      return;
    }
    if (definitions.has(id)) {
      console.warn('Duplicate wallpaper widget:', id);
      return;
    }
    definitions.set(id, { label, mount, className });
  }

  function mount(stage, controls, services) {
    const cards = [];
    const toggles = [];
    for (const [id, widget] of definitions) {
      const card = document.createElement('article');
      card.className = 'card';
      if (widget.className) card.classList.add(widget.className);
      card.dataset.widget = id;
      card.hidden = true;

      const caption = document.createElement('h2');
      caption.className = 'caption';
      caption.textContent = widget.label + ' ';

      const handle = document.createElement('button');
      handle.type = 'button';
      handle.className = 'handle';
      handle.textContent = '⠿';
      handle.setAttribute('aria-label', 'Di chuyển widget ' + widget.label);
      handle.setAttribute('aria-describedby', 'layout-help');
      caption.append(handle);

      const content = document.createElement('div');
      content.className = 'widget-content';
      card.append(caption, content);

      try {
        widget.mount(content, services);
      } catch (error) {
        console.error('Could not mount wallpaper widget:', id, error);
        continue;
      }

      const toggle = document.createElement('input');
      toggle.type = 'checkbox';
      toggle.value = id;
      const label = document.createElement('label');
      label.append(toggle, ' ' + widget.label);

      stage.append(card);
      controls.append(label);
      cards.push(card);
      toggles.push(toggle);
    }
    return { cards, toggles };
  }

  window.WallpaperWidgets = Object.freeze({ register, mount });
})();
