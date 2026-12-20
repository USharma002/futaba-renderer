// Renders \( \), \[ \] and $$ $$ maths with KaTeX on every page and in search results
const mathDelimiters = [
  { left: '$$', right: '$$', display: true },
  { left: '\\[', right: '\\]', display: true },
  { left: '\\(', right: '\\)', display: false },
];

document$.subscribe(() => {
  renderMathInElement(document.body, { delimiters: mathDelimiters });
});

const searchResults = document.querySelector('.md-search-result__list');
if (searchResults) {
  new MutationObserver(() => {
    renderMathInElement(searchResults, { delimiters: mathDelimiters, throwOnError: false });
  }).observe(searchResults, { childList: true });
}
