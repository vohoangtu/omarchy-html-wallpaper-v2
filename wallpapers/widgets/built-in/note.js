WallpaperWidgets.register({
  id: 'note',
  label: 'Ghi chú',
  mount(content, { readStorage, writeStorage }) {
    const key = 'omarchy_quick_note';
    const note = document.createElement('textarea');
    note.className = 'note';
    note.id = 'quickNote';
    note.placeholder = 'Ghi chú nhanh…';
    note.setAttribute('aria-label', 'Ghi chú nhanh');
    note.value = readStorage(key) || '';
    note.addEventListener('input', () => writeStorage(key, note.value));
    content.append(note);
  }
});
