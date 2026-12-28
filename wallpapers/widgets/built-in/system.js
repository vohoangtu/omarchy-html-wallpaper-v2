(() => {
  const numberFormat = new Intl.NumberFormat('vi-VN', { maximumFractionDigits: 1 });

  function usage(percent, detail = '') {
    return { text: `${Math.round(percent)}%`, detail, percent };
  }

  function capacity(data) {
    if (!data || !Number.isFinite(data.used) || !Number.isFinite(data.total) || data.total <= 0) return {};

    const large = data.total >= 1024 ** 4;
    const divisor = large ? 1024 ** 4 : 1024 ** 3;
    const unit = large ? 'TiB' : 'GiB';
    const used = numberFormat.format(data.used / divisor);
    const total = numberFormat.format(data.total / divisor);
    return usage(100 * data.used / data.total, `${used} / ${total} ${unit}`);
  }

  // Keys match the snapshot sent by src/systemstats.cpp.
  const metrics = {
    cpu: { label: 'CPU', format: percent => Number.isFinite(percent) ? usage(percent) : {} },
    memory: { label: 'RAM', format: capacity },
    disk: { label: 'Ổ đĩa /', format: capacity },
    temperature: {
      label: 'Nhiệt độ CPU',
      format: degrees => Number.isFinite(degrees) ? { text: `${numberFormat.format(degrees)} °C`, detail: '' } : {}
    }
  };

  function mountMetric(content, { label, format }) {
    const row = document.createElement('div');
    row.className = 'metric';
    row.innerHTML = `
      <span class="metric-label"></span>
      <span class="hint metric-detail"></span>
      <span class="metric-value">—</span>
      <meter min="0" max="100" hidden></meter>`;
    row.querySelector('.metric-label').textContent = label;
    const meter = row.querySelector('meter');
    meter.setAttribute('aria-label', `Mức sử dụng ${label}`);
    content.append(row);

    return data => {
      const { text = '—', detail = 'Không có dữ liệu', percent } = format(data);
      row.querySelector('.metric-value').textContent = text;
      row.querySelector('.metric-detail').textContent = detail;
      meter.hidden = !Number.isFinite(percent);
      if (!meter.hidden) meter.value = percent;
    };
  }

  WallpaperWidgets.register({
    id: 'system',
    label: 'Hệ thống',
    className: 'system-widget',
    mount(content) {
      const updates = Object.entries(metrics).map(([key, metric]) => [key, mountMetric(content, metric)]);
      const status = document.createElement('p');
      status.className = 'hint system-status';
      status.textContent = 'Đang chờ dữ liệu…';
      content.append(status);

      const timeout = setTimeout(() => {
        status.textContent = 'Cần chạy bằng ứng dụng wallpaper';
      }, 6000);
      window.addEventListener('omarchy-system-stats', ({ detail }) => {
        if (!detail) return;
        clearTimeout(timeout);
        status.hidden = true;
        for (const [key, update] of updates) update(detail[key]);
      });
    }
  });
})();
