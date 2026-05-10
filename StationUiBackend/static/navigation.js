function loadPage(url, pushState = true) {
  fetch(url, {
    headers: {
      "X-Requested-With": "XMLHttpRequest"
    }
  })
    .then(response => response.text())
    .then(html => {
      const pageContent = document.getElementById("page-content");
      if (!pageContent) return;

      pageContent.innerHTML = html;

      if (pushState) {
        history.pushState({}, "", url);
      }

      setupRouteLinks();

      if (typeof loadWebsiteSchedule === "function") {
        loadWebsiteSchedule();
      }

      closeNav();
      window.scrollTo(0, 0);
    })
    .catch(error => {
      console.error("Navigation error:", error);
    });
}

function setupRouteLinks() {
  document.querySelectorAll(".route-link").forEach(link => {
    link.addEventListener("click", function (e) {
      e.preventDefault();

      const url = this.getAttribute("href");
      loadPage(url);
    });
  });
}

window.addEventListener("popstate", function () {
  loadPage(window.location.pathname, false);
});

document.addEventListener("DOMContentLoaded", function () {
  setupRouteLinks();

  if (typeof loadWebsiteSchedule === "function") {
    loadWebsiteSchedule();
  }
});