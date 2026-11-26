WallpaperWidgets.register({
  id: 'clock',
  label: 'Đồng hồ',
  className: 'clock-widget',
  mount(content) {
    content.innerHTML = `
      <div class="clock-date" id="date"></div>
      <time class="clock-time" id="clock"></time>`;
    const clock = content.querySelector('#clock');
    const date = content.querySelector('#date');
    const twoDigits = number => String(number).padStart(2, '0');
    const dateFormat = new Intl.DateTimeFormat('vi-VN', { weekday: 'long', day: 'numeric', month: 'long' });

    function update() {
      const now = new Date();
      const time = `${twoDigits(now.getHours())}:${twoDigits(now.getMinutes())}`;
      clock.dateTime = time;
      clock.textContent = time;
      date.textContent = dateFormat.format(now);
      setTimeout(update, 60_000 - now.getTime() % 60_000);
    }

    update();
  }
});
