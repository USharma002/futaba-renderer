// Highlight the current section on the home and API pages.
document$.subscribe(() => {
  const menu = document.querySelector('.side-nav');
  if (!menu) return;
  let current = menu.querySelector('a.active, summary.active');
  if (current) current.scrollIntoView({ block: 'nearest' });

  const links = new Map([...menu.querySelectorAll('a[data-anchor]')].map(a => [a.dataset.anchor, a]));
  const headings = [...links.keys()].map(id => document.getElementById(id)).filter(Boolean);
  if (headings.length === 0) return;

  function setActive(link) {
    if (link === current) return;
    if (current) current.classList.remove('active');
    link.classList.add('active');
    current = link;
    link.scrollIntoView({ block: 'nearest' });
  }

  function spy() {
    let last = null;
    for (const heading of headings) {
      if (last !== null && heading.getBoundingClientRect().top > 90) break;
      last = heading;
    }
    if (last && last.getBoundingClientRect().top <= 90) setActive(links.get(last.id));
  }

  let ticking = false;
  window.addEventListener('scroll', () => {
    if (ticking) return;
    ticking = true;
    requestAnimationFrame(() => { ticking = false; spy(); });
  });
  spy();
});
