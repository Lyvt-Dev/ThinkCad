/* ThinkCad Website – Interaktionen */
(() => {
  'use strict';

  // E-Mail-Adresse für Lizenzanfragen eintragen, z. B. 'lizenz@thinkcad.de'.
  // Solange leer, führen die "Lizenz anfragen"-Buttons zum Abschnitt #kontakt bzw. zu GitHub.
  const CONTACT_EMAIL = '';

  if (CONTACT_EMAIL) {
    document.querySelectorAll('[data-contact]').forEach((a) => {
      a.href = `mailto:${CONTACT_EMAIL}?subject=${encodeURIComponent('ThinkCad Unternehmenslizenz')}`;
    });
  }

  // Jahr im Footer
  document.querySelectorAll('[data-year]').forEach((el) => { el.textContent = new Date().getFullYear(); });

  // Dropdown "Funktionen"
  document.querySelectorAll('.nav-drop').forEach((drop) => {
    const btn = drop.querySelector('button');
    const setOpen = (open) => { drop.classList.toggle('open', open); btn.setAttribute('aria-expanded', String(open)); };
    btn.addEventListener('click', (e) => { e.stopPropagation(); setOpen(!drop.classList.contains('open')); });
    drop.addEventListener('mouseenter', () => { if (matchMedia('(hover: hover)').matches) setOpen(true); });
    drop.addEventListener('mouseleave', () => { if (matchMedia('(hover: hover)').matches) setOpen(false); });
    drop.querySelectorAll('a').forEach((a) => a.addEventListener('click', () => setOpen(false)));
    document.addEventListener('click', () => setOpen(false));
    document.addEventListener('keydown', (e) => { if (e.key === 'Escape') setOpen(false); });
  });

  // Mobile Navigation
  const toggle = document.querySelector('.menu-toggle');
  const mobile = document.getElementById('mobile-nav');
  if (toggle && mobile) {
    const setMobile = (open) => {
      mobile.classList.toggle('open', open);
      toggle.setAttribute('aria-expanded', String(open));
      toggle.setAttribute('aria-label', open ? 'Menü schließen' : 'Menü öffnen');
      document.body.style.overflow = open ? 'hidden' : '';
    };
    toggle.addEventListener('click', () => setMobile(!mobile.classList.contains('open')));
    mobile.querySelectorAll('a').forEach((a) => a.addEventListener('click', () => setMobile(false)));
    addEventListener('resize', () => { if (innerWidth > 1080) setMobile(false); });
  }

  // Betriebssystem-Tabs im Download-Bereich (Linux automatisch vorauswählen)
  const tabs = [...document.querySelectorAll('.os-switch [role="tab"]')];
  const selectTab = (tab) => {
    tabs.forEach((t) => {
      const active = t === tab;
      t.setAttribute('aria-selected', String(active));
      document.getElementById(t.getAttribute('aria-controls')).hidden = !active;
    });
  };
  tabs.forEach((t) => t.addEventListener('click', () => selectTab(t)));
  if (/Linux/i.test(navigator.userAgent) && !/Android/i.test(navigator.userAgent)) {
    const linux = document.getElementById('tab-linux');
    if (linux) selectTab(linux);
  }

  // Einblend-Animationen beim Scrollen
  const revealEls = document.querySelectorAll('.reveal, .hero-shot');
  if ('IntersectionObserver' in window) {
    const io = new IntersectionObserver((entries) => {
      entries.forEach((entry) => {
        if (entry.isIntersecting) { entry.target.classList.add('in'); io.unobserve(entry.target); }
      });
    }, { threshold: 0.12, rootMargin: '0px 0px -40px 0px' });
    revealEls.forEach((el) => io.observe(el));
  } else {
    revealEls.forEach((el) => el.classList.add('in'));
  }

  // Zahlen hochzählen
  const counters = document.querySelectorAll('[data-count]');
  if ('IntersectionObserver' in window && !matchMedia('(prefers-reduced-motion: reduce)').matches) {
    const co = new IntersectionObserver((entries) => {
      entries.forEach((entry) => {
        if (!entry.isIntersecting) return;
        const el = entry.target; const target = Number(el.dataset.count); const start = performance.now();
        const step = (now) => {
          const p = Math.min(1, (now - start) / 1200);
          el.textContent = Math.round(target * (1 - Math.pow(1 - p, 3)));
          if (p < 1) requestAnimationFrame(step);
        };
        requestAnimationFrame(step); co.unobserve(el);
      });
    }, { threshold: 0.6 });
    counters.forEach((c) => co.observe(c));
  }

  // Teilen-Button
  document.querySelectorAll('[data-share]').forEach((btn) => {
    btn.addEventListener('click', async (e) => {
      e.preventDefault();
      const data = { title: 'ThinkCad', text: 'Elektronik simulieren. Arduino programmieren.', url: location.href };
      try {
        if (navigator.share) await navigator.share(data);
        else if (navigator.clipboard) { await navigator.clipboard.writeText(location.href); btn.setAttribute('aria-label', 'Link kopiert'); }
      } catch (_) { /* abgebrochen */ }
    });
  });
})();
