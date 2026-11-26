(() => {
  const numberFormat = new Intl.NumberFormat('vi-VN', { maximumFractionDigits: 1 });
  const unavailable = 'Không đọc được dữ liệu';
  const subscribers = [];

  const statsTimeout = setTimeout(() => {
    for (const update of subscribers) update(null);
  }, 6000);
  window.addEventListener('omarchy-system-stats', ({ detail }) => {
    if (!detail) return;
    clearTimeout(statsTimeout);
    for (const update of subscribers) update(detail);
  });

  function registerMetric(id, label, format, meterLabel) {
    WallpaperWidgets.register({
      id,
      label,
      className: 'metric',
      mount(content) {
        const value = document.createElement('div');
        value.className = 'metric-value';
        value.textContent = '—';
        content.append(value);

        const meter = meterLabel ? document.createElement('meter') : null;
        if (meter) {
          meter.min = 0;
          meter.max = 100;
          meter.hidden = true;
          meter.setAttribute('aria-label', meterLabel);
          content.append(meter);
        }

        const description = document.createElement('p');
        description.className = 'hint metric-detail';
        description.textContent = 'Đang chờ dữ liệu…';
        content.append(description);

        subscribers.push(snapshot => {
          if (!snapshot) {
            description.textContent = 'Cần chạy bằng ứng dụng wallpaper';
            return;
          }
          const { text = '—', detail = unavailable, percent } = format(snapshot[id]);
          value.textContent = text;
          description.textContent = detail;
          if (meter) {
            meter.hidden = !Number.isFinite(percent);
            if (!meter.hidden) meter.value = percent;
          }
        });
      }
    });
  }

  function usage(percent, detail) {
    return { text: `${Math.round(percent)}%`, detail, percent };
  }

  function capacity(data) {
    if (!data || !Number.isFinite(data.used) || !Number.isFinite(data.total) || data.total <= 0) return {};

    const large = data.total >= 1024 ** 4;
    const divisor = large ? 1024 ** 4 : 1024 ** 3;
    const unit = large ? 'TiB' : 'GiB';
    const used = numberFormat.format(data.used / divisor);
    const total = numberFormat.format(data.total / divisor);
    return usage(100 * data.used / data.total, `${used} / ${total} ${unit} đã dùng`);
  }

  registerMetric('cpu', 'CPU', percent => Number.isFinite(percent)
    ? usage(percent, 'Mức sử dụng toàn bộ CPU')
    : {}, 'Mức sử dụng CPU');
  registerMetric('memory', 'RAM', capacity, 'Mức sử dụng RAM');
  registerMetric('disk', 'Ổ đĩa /', capacity, 'Mức sử dụng phân vùng hệ thống');
  registerMetric('temperature', 'Nhiệt độ CPU', degrees => Number.isFinite(degrees)
    ? { text: `${numberFormat.format(degrees)} °C`, detail: 'Cảm biến CPU' }
    : { detail: 'Không có dữ liệu cảm biến CPU' });
})();
