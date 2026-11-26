WallpaperWidgets.register({
  id: 'counter',
  label: 'Bộ đếm',
  mount(content) {
    content.innerHTML = `
      <div class="counter-row">
        <output class="count" id="counterValue" aria-live="polite">0</output>
        <button id="clickCounter" type="button">Tăng +1</button>
      </div>`;
    const output = content.querySelector('output');
    let count = 0;
    content.querySelector('button').addEventListener('click', () => {
      output.textContent = ++count;
    });
  }
});
