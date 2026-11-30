/* ThinkCad Website – Interaktionen */
(() => {
  'use strict';

  // E-Mail-Adresse für Lizenzanfragen eintragen, z. B. 'lizenz@thinkcad.de'.
  // Solange leer, führen die "Lizenz anfragen"-Buttons zum Kontaktbereich bzw. zu GitHub.
  const CONTACT_EMAIL = '';

  if (CONTACT_EMAIL) {
    document.querySelectorAll('[data-contact]').forEach((a) => {
      const subject = `ThinkCad ${a.dataset.contact || 'Lizenz'}`;
      a.href = `mailto:${CONTACT_EMAIL}?subject=${encodeURIComponent(subject)}`;
    });
  }

  document.querySelectorAll('[data-current-year]').forEach((el) => { el.textContent = new Date().getFullYear(); });

  // Dropdown "Funktionen"
  document.querySelectorAll('.nav-drop').forEach((drop) => {
    const btn = drop.querySelector('button');
    const hover = matchMedia('(hover: hover)');
    const setOpen = (open) => { drop.classList.toggle('open', open); btn.setAttribute('aria-expanded', String(open)); };
    btn.addEventListener('click', (e) => { e.stopPropagation(); setOpen(!drop.classList.contains('open')); });
    drop.addEventListener('mouseenter', () => { if (hover.matches) setOpen(true); });
    drop.addEventListener('mouseleave', () => { if (hover.matches) setOpen(false); });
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

  // Tablists (Werkzeuge + Betriebssystem), mit Pfeiltasten bedienbar
  document.querySelectorAll('[role="tablist"]').forEach((list) => {
    const tabs = [...list.querySelectorAll('[role="tab"]')];
    const select = (tab, focus) => {
      tabs.forEach((t) => {
        const active = t === tab;
        t.setAttribute('aria-selected', String(active));
        t.tabIndex = active ? 0 : -1;
        const panel = document.getElementById(t.getAttribute('aria-controls'));
        if (panel) panel.hidden = !active;
      });
      if (focus) tab.focus();
    };
    tabs.forEach((t, i) => {
      t.addEventListener('click', () => select(t));
      t.addEventListener('keydown', (e) => {
        if (e.key !== 'ArrowRight' && e.key !== 'ArrowLeft') return;
        e.preventDefault();
        const next = tabs[(i + (e.key === 'ArrowRight' ? 1 : -1) + tabs.length) % tabs.length];
        select(next, true);
      });
    });
    list._select = select;
  });

  // Linux-Nutzer sehen direkt den Linux-Download
  if (/Linux/i.test(navigator.userAgent) && !/Android/i.test(navigator.userAgent)) {
    const linux = document.getElementById('tab-linux');
    if (linux) linux.closest('[role="tablist"]')._select(linux);
  }

  // Abrechnung: Quartal / Jahr
  const billingBtns = document.querySelectorAll('[data-billing]');
  billingBtns.forEach((btn) => {
    btn.addEventListener('click', () => {
      const mode = btn.dataset.billing;
      billingBtns.forEach((b) => b.setAttribute('aria-pressed', String(b === btn)));
      document.querySelectorAll('[data-quarter]').forEach((el) => {
        el.textContent = el.dataset[mode];
      });
    });
  });

  // Einblenden beim Scrollen
  const revealEls = document.querySelectorAll('.reveal');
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
  if ('IntersectionObserver' in window && !matchMedia('(prefers-reduced-motion: reduce)').matches) {
    const co = new IntersectionObserver((entries) => {
      entries.forEach((entry) => {
        if (!entry.isIntersecting) return;
        const el = entry.target; const target = Number(el.dataset.count); const start = performance.now();
        const step = (now) => {
          const p = Math.min(1, (now - start) / 1100);
          el.textContent = Math.round(target * (1 - Math.pow(1 - p, 3)));
          if (p < 1) requestAnimationFrame(step);
        };
        requestAnimationFrame(step); co.unobserve(el);
      });
    }, { threshold: 0.6 });
    document.querySelectorAll('[data-count]').forEach((c) => co.observe(c));
  }

  // Teilen
  document.querySelectorAll('[data-share]').forEach((btn) => {
    btn.addEventListener('click', async (e) => {
      e.preventDefault();
      try {
        if (navigator.share) await navigator.share({ title: 'ThinkCad', url: location.href });
        else if (navigator.clipboard) { await navigator.clipboard.writeText(location.href); btn.setAttribute('aria-label', 'Link kopiert'); }
      } catch (_) { /* abgebrochen */ }
    });
  });
})();
