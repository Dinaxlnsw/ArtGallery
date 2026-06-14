const Auth = {
  get: () => JSON.parse(localStorage.getItem('ag_user') || 'null'),
  set: (u) => localStorage.setItem('ag_user', JSON.stringify(u)),
  out: () => { localStorage.removeItem('ag_user'); location.href = '/login.html'; }
};

function toast(msg, type = 'default') {
  let el = document.getElementById('toast');
  if (!el) {
    el = document.createElement('div');
    el.id = 'toast'; el.className = 'toast';
    document.body.appendChild(el);
  }
  el.textContent = msg;
  el.className = `toast ${type}`;
  el.classList.add('show');
  setTimeout(() => el.classList.remove('show'), 2800);
}

function getUser() { return Auth.get(); }
const H = () => {
  const u = Auth.get();
  const h = { 'Content-Type': 'application/json' };
  if (u) h['X-User-Id'] = u.id;
  return h;
};

async function api(method, url, body) {
  const opts = { method, headers: H() };
  if (body) opts.body = JSON.stringify(body);
  try {
    const r = await fetch(url, opts);
    return r.json();
  } catch (e) {
    return { error: 'Network error' };
  }
}

async function apiForm(url, formData) {
  const u = Auth.get();
  const headers = {};
  if (u) headers['X-User-Id'] = u.id;
  try {
    const r = await fetch(url, { method: 'POST', headers, body: formData });
    return r.json();
  } catch (e) {
    return { error: 'Network error' };
  }
}

async function apiFormPut(url, formData) {
  const u = Auth.get();
  const headers = {};
  if (u) headers['X-User-Id'] = u.id;
  try {
    const r = await fetch(url, { method: 'PUT', headers, body: formData });
    return r.json();
  } catch (e) {
    return { error: 'Network error' };
  }
}

function validateEmail(email) {
  return /^[^\s@]+@[^\s@]+\.[^\s@]+$/.test(email);
}
function showError(id, msg) {
  const el = document.getElementById(id);
  if (el) { el.textContent = msg; el.style.display = msg ? 'block' : 'none'; }
}
function clearErrors(...ids) {
  ids.forEach(id => showError(id, ''));
}

function renderHeader() {
  const u = Auth.get();
  const nav = document.getElementById('header-nav');
  if (!nav) return;
  if (u) {
    const avatar = u.avatar
      ? `/uploads/${u.avatar}`
      : `data:image/svg+xml,<svg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 40 40'><circle cx='20' cy='20' r='20' fill='%23c98986'/></svg>`;
    nav.innerHTML = `
      <a href="/upload.html"><button class="btn-header primary">+ CREATE</button></a>
      <a href="/collections.html"><button class="btn-header">Collections</button></a>
      <a href="/profile.html?id=${u.id}">
        <img class="avatar-mini" src="${avatar}" alt="avatar">
      </a>
      ${u.role === 'admin' ? `<a href="/admin.html"><button class="btn-header" style="background:rgba(255,255,255,.25)">⚙ Admin</button></a>` : ''}
      <button class="btn-header" onclick="Auth.out()">Logout</button>`;
  } else {
    nav.innerHTML = `
      <a href="/login.html"><button class="btn-header">Login</button></a>
      <a href="/register.html"><button class="btn-header primary">Sign up</button></a>`;
  }
}

function artCard(a, liked = false) {
  const img = a.image_url
    ? `<img class="art-card-image" src="/uploads/${a.image_url}" alt="${escHtml(a.title)}" loading="lazy" onerror="this.parentNode.innerHTML='<div class=art-card-img-placeholder>🎨</div>'">`
    : `<div class="art-card-img-placeholder">🎨</div>`;
  const draftBadge = a.is_draft ? `<span class="draft-badge">Draft</span>` : '';
  const nsfwBadge  = a.category === 'nsfw'
    ? `<span class="nsfw-badge" style="position:absolute;top:6px;right:6px;background:#c0392b;color:#fff;font-size:10px;font-weight:700;padding:2px 6px;border-radius:4px">18+</span>`
    : '';
  return `
    <div class="art-card" onclick="openArtModal(${a.id})">
      <div style="position:relative">${img}${draftBadge}${nsfwBadge}</div>
      <div class="art-card-body">
        <div class="art-card-title">${escHtml(a.title)}</div>
        <div class="art-card-author">@${escHtml(a.author_name)}</div>
        <div class="art-card-footer">
          <button class="like-btn ${liked?'liked':''}" id="like-${a.id}"
            onclick="event.stopPropagation();toggleLike(${a.id})">
            ♥ <span id="lc-${a.id}">${a.likes_count}</span>
          </button>
          <span>💬 ${a.comments_count}</span>
        </div>
      </div>
    </div>`;
}

function escHtml(s) {
  return String(s || '')
    .replace(/&/g,'&amp;')
    .replace(/</g,'&lt;')
    .replace(/>/g,'&gt;')
    .replace(/"/g,'&quot;');
}

async function openArtModal(id) {
  const overlay = document.getElementById('art-modal');
  overlay.classList.add('open');
  document.getElementById('modal-body').innerHTML = `
    <div class="modal-loading"><div class="spinner"></div></div>`;

  const [a, comments] = await Promise.all([
    api('GET', `/api/artworks/${id}`),
    api('GET', `/api/comments/${id}`)
  ]);

  const u = Auth.get();
  let liked = false;
  if (u) {
    const lr = await api('GET', `/api/liked/${id}/${u.id}`);
    liked = lr.liked;
  }

  let collectionsHtml = '';
  if (u) {
    const cols = await api('GET', `/api/collections/${u.id}`);
    if (Array.isArray(cols) && cols.length) {
      collectionsHtml = `
        <div class="add-to-col-wrap" style="margin-top:8px">
          <select id="col-select" class="col-select-dropdown">
            <option value="">— Add to collection —</option>
            ${cols.map(c => `<option value="${c.id}">${escHtml(c.title)}</option>`).join('')}
          </select>
          <button class="btn btn-secondary" onclick="addToCollection(${a.id})" style="margin-left:8px">Add</button>
        </div>`;
    } else {
      collectionsHtml = `<div style="font-size:12px;color:#aaa;margin-top:8px">
        <a href="/collections.html" style="color:#a4233a">Create a collection</a> to save artworks
      </div>`;
    }
  }

  const img = a.image_url
    ? `<img class="modal-image" src="/uploads/${a.image_url}" alt="${escHtml(a.title)}"
         onerror="this.style.display='none'">`
    : `<div class="modal-image" style="background:#f5cece;display:flex;align-items:center;justify-content:center;font-size:64px">🎨</div>`;

  const tags = a.tags ? a.tags.split(',').map(t => t.trim()).filter(Boolean).map(t =>
    `<span class="tag-pill tag-clickable" data-tag="${escHtml(t)}">${escHtml(t)}</span>`
  ).join('') : '';

  const canDelete = u && (u.id === a.user_id || u.role === 'admin');
  const canEdit   = u && u.id === a.user_id;
  const commentHtml = renderComments(comments, u, a.id);

  document.getElementById('modal-body').innerHTML = `
    ${img}
    <div class="modal-title">${escHtml(a.title)}${a.is_draft ? ' <span class="draft-badge">Draft</span>' : ''}${a.category === 'nsfw' ? ' <span style="background:#c0392b;color:#fff;font-size:11px;padding:2px 7px;border-radius:4px;margin-left:6px">18+</span>' : ''}</div>
    <div class="modal-author">@${escHtml(a.author_name)} &bull; <span class="cat-label">${escHtml(a.category)}</span></div>
    <div class="modal-desc">${escHtml(a.description || '')}</div>
    <div class="modal-tags">${tags}</div>
    <div class="modal-actions">
      <button class="btn btn-secondary like-btn ${liked?'liked':''}" id="modal-like"
        onclick="toggleLike(${a.id}, true)">
        ♥ <span id="modal-lc">${a.likes_count}</span>
      </button>
      ${canEdit   ? `<button class="btn btn-secondary" onclick="location.href='/edit.html?id=${a.id}'">✏ Edit</button>` : ''}
      ${canDelete ? `<button class="btn btn-danger" onclick="deleteArt(${a.id})">🗑 Delete</button>` : ''}
    </div>
    ${collectionsHtml}
    <div class="comments-title">Comments</div>
    <div id="modal-comments">${commentHtml}</div>
    ${u ? `
      <div class="comment-input-row" style="margin-top:12px">
        <input id="comment-text" placeholder="Add a comment…" maxlength="1000"
          onkeydown="if(event.key==='Enter')postComment(${a.id})">
        <button class="btn btn-primary" onclick="postComment(${a.id})">Send</button>
      </div>
      <div id="comment-error" style="color:#c0392b;font-size:12px;margin-top:4px;display:none"></div>` : ''}`;

  document.querySelectorAll('.tag-clickable').forEach(el => {
    el.addEventListener('click', () => {
      closeModal();
      loadGallery('', _activeCategory, el.dataset.tag);
    });
  });
}

async function addToCollection(artId) {
  const sel = document.getElementById('col-select');
  if (!sel || !sel.value) { toast('Select a collection first', 'error'); return; }
  const colId = parseInt(sel.value);
  const r = await api('POST', `/api/collection-items`, { collection_id: colId, artwork_id: artId });
  if (r.error) { toast(r.error, 'error'); return; }
  toast('Added to collection!', 'success');
  sel.value = '';
}

function renderComments(comments, u, artId) {
  if (!comments || !comments.length)
    return '<div style="color:#aaa;font-size:13px;padding:8px 0">No comments yet</div>';
  return comments.map(c => {
    const canDel = u && (u.id === c.user_id || u.role === 'admin');
    return `
      <div class="comment-item" id="comment-${c.id}">
        <div class="comment-header">
          <span class="comment-author">@${escHtml(c.username)}</span>
          <span class="comment-date">${formatDate(c.created_at)}</span>
          ${canDel ? `<button class="comment-del-btn" onclick="deleteComment(${c.id})" title="Delete">✕</button>` : ''}
        </div>
        <div class="comment-content">${escHtml(c.content)}</div>
      </div>`;
  }).join('');
}

function formatDate(str) {
  if (!str) return '';
  try {
    const d = new Date(str.replace(' ', 'T'));
    return d.toLocaleDateString('en-GB', { day: 'numeric', month: 'short', year: 'numeric' });
  } catch { return str; }
}

function closeModal() {
  document.getElementById('art-modal').classList.remove('open');
}

async function toggleLike(artId, inModal = false) {
  const u = Auth.get();
  if (!u) { toast('Login to like', 'error'); return; }
  const r = await api('POST', `/api/like/${artId}`);
  if (r.error) return;
  const ids = inModal
    ? ['modal-like', `like-${artId}`, 'modal-lc', `lc-${artId}`]
    : [`like-${artId}`, 'modal-like', `lc-${artId}`, 'modal-lc'];
  const btn  = document.getElementById(ids[0]);
  const btn2 = document.getElementById(ids[1]);
  const lc   = document.getElementById(ids[2]);
  const lc2  = document.getElementById(ids[3]);
  [btn, btn2].forEach(b => b?.classList.toggle('liked', r.liked));
  [lc, lc2].forEach(l => {
    if (l) l.textContent = parseInt(l.textContent) + (r.liked ? 1 : -1);
  });
}

async function postComment(artId) {
  const input = document.getElementById('comment-text');
  const errEl = document.getElementById('comment-error');
  const text  = input.value.trim();
  if (errEl) { errEl.textContent = ''; errEl.style.display = 'none'; }
  if (!text) {
    if (errEl) { errEl.textContent = 'Comment cannot be empty'; errEl.style.display = 'block'; }
    return;
  }
  if (text.length > 1000) {
    if (errEl) { errEl.textContent = 'Max 1000 characters'; errEl.style.display = 'block'; }
    return;
  }
  const r = await api('POST', `/api/comments/${artId}`, { content: text });
  if (r.error) {
    if (errEl) { errEl.textContent = r.error; errEl.style.display = 'block'; }
    return;
  }
  if (r.id) {
    input.value = '';
    const u = Auth.get();
    const box = document.getElementById('modal-comments');
    if (box.querySelector('div[style]')) box.innerHTML = '';
    const canDel = u && (u.id === r.user_id || u.role === 'admin');
    box.insertAdjacentHTML('beforeend', `
      <div class="comment-item comment-new" id="comment-${r.id}">
        <div class="comment-header">
          <span class="comment-author">@${escHtml(r.username)}</span>
          <span class="comment-date">${formatDate(r.created_at)}</span>
          ${canDel ? `<button class="comment-del-btn" onclick="deleteComment(${r.id})" title="Delete">✕</button>` : ''}
        </div>
        <div class="comment-content">${escHtml(r.content)}</div>
      </div>`);
  }
}

async function deleteComment(id) {
  if (!confirm('Delete this comment?')) return;
  const r = await api('DELETE', `/api/comments/${id}`);
  if (r.error) { toast(r.error, 'error'); return; }
  const el = document.getElementById(`comment-${id}`);
  if (el) {
    el.style.opacity = '0';
    el.style.transform = 'translateX(20px)';
    el.style.transition = 'all .3s';
    setTimeout(() => el.remove(), 300);
  }
  toast('Comment deleted');
}

async function deleteArt(id) {
  if (!confirm('Delete this artwork?')) return;
  const r = await api('DELETE', `/api/artworks/${id}`);
  if (r.error) { toast(r.error, 'error'); return; }
  closeModal();
  toast('Artwork deleted');
  const card = document.querySelector(`[data-art="${id}"]`);
  if (card) {
    card.style.opacity = '0';
    card.style.transform = 'scale(.9)';
    card.style.transition = 'all .3s';
    setTimeout(() => card.remove(), 300);
  }
  if (document.getElementById('art-grid')) loadGallery();
}

async function initIndex() {
  renderHeader();

  const params = new URLSearchParams(location.search);
  const initQ   = params.get('q')        || '';
  const initTag = params.get('tag')      || '';
  const initCat = params.get('category') || '';

  const si = document.getElementById('header-search-input');
  if (si) si.value = initQ || initTag;

  await loadGallery(initQ, initCat, initTag);

  document.querySelectorAll('.mood-card').forEach(btn => {
    btn.addEventListener('click', () => {
      const mood = btn.dataset.mood;
      if (si) si.value = mood;
      loadGallery(mood);
    });
  });

  si?.addEventListener('keydown', e => {
    if (e.key === 'Enter') loadGallery(si.value.trim());
  });
  document.getElementById('search-btn')?.addEventListener('click', () => {
    if (si) loadGallery(si.value.trim());
  });

  document.querySelectorAll('.sidebar-item').forEach(el => {
    el.addEventListener('click', () => {
      _activeCategory = el.dataset.cat || '';
      loadGallery('', _activeCategory, _activeTag);
    });
  });

  loadTagSidebar();
}

async function loadTagSidebar() {
  const tags = await api('GET', '/api/tags');
  const tagBox = document.getElementById('tag-list');
  if (!tagBox || !Array.isArray(tags)) return;
  if (!tags.length) {
    tagBox.innerHTML = '<div style="color:#bbb;font-size:12px">No tags yet</div>';
    return;
  }
  tagBox.innerHTML = '';
  tags.forEach(t => {
    const span = document.createElement('span');
    span.className = 'tag-pill';
    span.textContent = t;
    span.addEventListener('click', () => loadGallery('', '', t));
    tagBox.appendChild(span);
  });
}

let _activeCategory = '';
let _activeTag = '';

async function loadGallery(q = '', category = '', tag = '') {
  if (category !== undefined) _activeCategory = category;
  if (tag !== undefined)      _activeTag = tag;

  document.querySelectorAll('.sidebar-item').forEach(el => {
    el.classList.toggle('active', el.dataset.cat === _activeCategory);
  });
  document.querySelectorAll('#tag-list .tag-pill').forEach(el => {
    el.classList.toggle('active', el.textContent.trim() === _activeTag);
  });

  const grid = document.getElementById('art-grid');
  if (!grid) return;
  grid.innerHTML = `<div class="gallery-loading"><div class="spinner"></div></div>`;

  const params = new URLSearchParams();
  if (_activeTag)      params.set('tag', _activeTag);
  else if (q)          params.set('q', q);
  if (_activeCategory) params.set('category', _activeCategory);
  const paramStr = params.toString();
  let url = '/api/artworks' + (paramStr ? '?' + paramStr : '');

  const arts = await api('GET', url);
  const u    = Auth.get();

  let filtered = Array.isArray(arts) ? arts : [];
  if (_activeCategory !== 'nsfw') {
    filtered = filtered.filter(a => a.category !== 'nsfw');
  }

  let likedIds = [];
  if (u && filtered.length) {
    const results = await Promise.all(
      filtered.map(a => api('GET', `/api/liked/${a.id}/${u.id}`).then(r => r.liked ? a.id : null))
    );
    likedIds = results.filter(Boolean);
  }

  if (!filtered.length) {
    grid.innerHTML = `
      <div class="empty-state">
        <div style="font-size:48px;margin-bottom:12px">🎨</div>
        <div>No artworks found</div>
        ${q || _activeTag ? `<button class="btn btn-secondary" style="margin-top:12px" onclick="loadGallery()">Clear filter</button>` : ''}
      </div>`;
    return;
  }

  grid.innerHTML = filtered.map((a, i) =>
    `<div data-art="${a.id}" class="art-card-wrap" style="animation-delay:${i*40}ms">${artCard(a, likedIds.includes(a.id))}</div>`
  ).join('');
}

function initLogin() {
  const form = document.getElementById('login-form');
  if (!form) return;
  form.addEventListener('submit', async e => {
    e.preventDefault();
    clearErrors('error-msg');
    const email    = document.getElementById('email').value.trim();
    const password = document.getElementById('password').value;
    if (!validateEmail(email)) { showError('error-msg', 'Invalid email format'); return; }
    if (!password)              { showError('error-msg', 'Password required'); return; }
    const btn = form.querySelector('[type=submit]');
    btn.disabled = true; btn.textContent = 'Logging in…';
    const r = await api('POST', '/api/login', { email, password });
    btn.disabled = false; btn.textContent = 'Login';
    if (r.id) {
      Auth.set(r);
      location.href = r.role === 'admin' ? '/admin.html' : '/';
    } else {
      showError('error-msg', r.error || 'Login failed');
    }
  });
}

function initRegister() {
  const form = document.getElementById('register-form');
  if (!form) return;
  form.addEventListener('submit', async e => {
    e.preventDefault();
    clearErrors('error-msg');
    const username = document.getElementById('username').value.trim();
    const email    = document.getElementById('email').value.trim();
    const password = document.getElementById('password').value;
    if (username.length < 2)    { showError('error-msg', 'Username must be at least 2 characters'); return; }
    if (!validateEmail(email))  { showError('error-msg', 'Invalid email format'); return; }
    if (password.length < 6)    { showError('error-msg', 'Password must be at least 6 characters'); return; }
    const btn = form.querySelector('[type=submit]');
    btn.disabled = true; btn.textContent = 'Creating account…';
    const r = await api('POST', '/api/register', { username, email, password });
    btn.disabled = false; btn.textContent = 'Create account';
    if (r.id) {
      toast('Account created! Please login.', 'success');
      setTimeout(() => location.href = '/login.html', 1200);
    } else {
      showError('error-msg', r.error || 'Registration failed');
    }
  });
}

async function initProfile() {
  const params = new URLSearchParams(location.search);
  const uid = parseInt(params.get('id')) || Auth.get()?.id;
  if (!uid) { location.href = '/login.html'; return; }

  renderHeader();
  const me       = Auth.get();
  const profile  = await api('GET', `/api/profile/${uid}`);
  const artworks = await api('GET', `/api/artworks/user/${uid}`);

  if (profile.error) {
    document.getElementById('profile-area').innerHTML =
      '<div style="color:#aaa;padding:40px">User not found</div>';
    return;
  }

  const avatarSrc = profile.avatar
    ? `/uploads/${profile.avatar}`
    : `data:image/svg+xml,<svg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 100 100'><circle cx='50' cy='50' r='50' fill='%23c98986'/></svg>`;

  const publicArtworks = artworks.filter(a => !a.is_draft);
  const draftArtworks  = (me && me.id === uid) ? artworks.filter(a => a.is_draft) : [];

  document.getElementById('profile-area').innerHTML = `
    <div class="profile-header">
      <img class="profile-avatar" id="prof-avatar" src="${avatarSrc}" alt="avatar">
      <div class="profile-info">
        <div class="profile-name">${escHtml(profile.username)}</div>
        <span class="profile-role">${escHtml(profile.role)}</span>
        <div class="profile-bio" id="bio-display">${escHtml(profile.bio || 'No bio yet.')}</div>
        <div class="profile-stats">
          <div class="profile-stat">
            <div class="profile-stat-n">${publicArtworks.length}</div>
            <div class="profile-stat-l">Works</div>
          </div>
          ${draftArtworks.length ? `
          <div class="profile-stat">
            <div class="profile-stat-n">${draftArtworks.length}</div>
            <div class="profile-stat-l">Drafts</div>
          </div>` : ''}
        </div>
        ${me && me.id === uid ? `
        <div style="margin-top:14px;display:flex;gap:10px;flex-wrap:wrap">
          <button class="btn btn-secondary" onclick="toggleEditPanel()">✏ Edit Profile</button>
          <label class="btn btn-secondary" style="cursor:pointer">
            📷 Avatar
            <input type="file" accept="image/*" hidden onchange="uploadAvatar(this)">
          </label>
        </div>
        <div id="edit-panel" style="display:none;margin-top:16px">
          <div class="form-group">
            <label>Bio <span style="font-weight:400;color:#aaa">(max 500 chars)</span></label>
            <textarea id="edit-bio" rows="3" maxlength="500">${escHtml(profile.bio||'')}</textarea>
            <div style="text-align:right;font-size:11px;color:#aaa" id="bio-counter">${(profile.bio||'').length}/500</div>
          </div>
          <div style="display:flex;gap:10px">
            <button class="btn btn-primary" onclick="saveProfile(${uid})">Save</button>
            <button class="btn btn-secondary" onclick="toggleEditPanel()">Cancel</button>
          </div>
        </div>` : ''}
      </div>
    </div>

    <div class="section-title" style="margin-top:8px">Artworks</div>
    <div class="art-grid" id="profile-art-grid">
      ${publicArtworks.length
        ? publicArtworks.map(a => `<div data-art="${a.id}" class="art-card-wrap">${artCard(a)}</div>`).join('')
        : '<div style="color:#aaa;padding:20px">No artworks yet</div>'}
    </div>

    ${draftArtworks.length ? `
    <div class="section-title" style="margin-top:28px">
      Drafts <span style="font-size:13px;font-weight:400;color:#aaa">(only visible to you)</span>
    </div>
    <div class="art-grid" id="profile-draft-grid">
      ${draftArtworks.map(a => `<div data-art="${a.id}" class="art-card-wrap">${artCard(a)}</div>`).join('')}
    </div>` : ''}`;

  const bioEl = document.getElementById('edit-bio');
  const cntEl = document.getElementById('bio-counter');
  if (bioEl && cntEl) {
    bioEl.addEventListener('input', () => { cntEl.textContent = `${bioEl.value.length}/500`; });
  }
}

function toggleEditPanel() {
  const p = document.getElementById('edit-panel');
  if (p) p.style.display = p.style.display === 'none' ? 'block' : 'none';
}

async function uploadAvatar(input) {
  const file = input.files[0];
  if (!file) return;
  const fd = new FormData(); fd.append('avatar', file);
  const r = await apiForm('/api/upload-avatar', fd);
  if (r.avatar) {
    document.getElementById('prof-avatar').src = `/uploads/${r.avatar}`;
    const u = Auth.get(); u.avatar = r.avatar; Auth.set(u);
    renderHeader();
    toast('Avatar updated!', 'success');
  } else {
    toast(r.error || 'Upload failed', 'error');
  }
}

async function saveProfile(uid) {
  const bio = document.getElementById('edit-bio').value.trim();
  if (bio.length > 500) { toast('Bio too long (max 500)', 'error'); return; }
  const u = Auth.get();
  const r = await api('POST', `/api/profile/${uid}`, { bio, avatar: u?.avatar || '' });
  if (r.id) {
    Auth.set(r);
    toast('Saved!', 'success');
    document.getElementById('edit-panel').style.display = 'none';
    const bd = document.getElementById('bio-display');
    if (bd) bd.textContent = r.bio || 'No bio yet.';
  } else {
    toast(r.error || 'Save failed', 'error');
  }
}

function initUpload() {
  const u = Auth.get();
  if (!u) { location.href = '/login.html'; return; }
  renderHeader();

  let selectedCategory = '';
  let selectedFile     = null;

  document.querySelectorAll('.cat-chip').forEach(chip => {
    chip.addEventListener('click', () => {
      document.querySelectorAll('.cat-chip').forEach(c => c.classList.remove('selected'));
      chip.classList.add('selected');
      selectedCategory = chip.dataset.cat;
    });
  });

  const drop      = document.getElementById('drop-zone');
  const preview   = document.getElementById('img-preview');
  const fileInput = document.getElementById('file-input');

  drop.addEventListener('click', () => fileInput.click());
  drop.addEventListener('dragover',  e => { e.preventDefault(); drop.classList.add('drag-over'); });
  drop.addEventListener('dragleave', () => drop.classList.remove('drag-over'));
  drop.addEventListener('drop', e => {
    e.preventDefault(); drop.classList.remove('drag-over');
    if (e.dataTransfer.files[0]) setFile(e.dataTransfer.files[0]);
  });
  fileInput.addEventListener('change', () => { if (fileInput.files[0]) setFile(fileInput.files[0]); });

  function setFile(f) {
    if (!f.type.startsWith('image/')) { toast('Only image files allowed', 'error'); return; }
    if (f.size > 10 * 1024 * 1024)   { toast('File too large (max 10 MB)', 'error'); return; }
    selectedFile = f;
    const reader = new FileReader();
    reader.onload = ev => {
      preview.src = ev.target.result;
      preview.style.display = 'block';
      drop.style.display = 'none';
    };
    reader.readAsDataURL(f);
  }

  const tagsInput  = document.getElementById('tags');
  const tagPreview = document.getElementById('tag-preview');
  if (tagsInput && tagPreview) {
    tagsInput.addEventListener('input', () => {
      const tags = tagsInput.value.split(',').map(t => t.trim()).filter(Boolean);
      tagPreview.innerHTML = tags.map(t => `<span class="tag-pill">${escHtml(t)}</span>`).join('');
    });
  }

  async function submitArtwork(isDraft) {
    const title = document.getElementById('title').value.trim();
    const desc  = document.getElementById('description').value.trim();
    const tags  = document.getElementById('tags').value.trim();

    clearErrors('upload-error');
    if (!title) { showError('upload-error', 'Title is required'); return; }
    if (title.length > 255) { showError('upload-error', 'Title too long (max 255 chars)'); return; }

    const fd = new FormData();
    fd.append('title',       title);
    fd.append('description', desc);
    fd.append('category',    selectedCategory);
    fd.append('tags',        tags);
    fd.append('is_draft',    isDraft ? '1' : '0');
    if (selectedFile) fd.append('image', selectedFile);

    const btn = isDraft
      ? document.getElementById('draft-btn')
      : document.querySelector('#upload-form [type=submit]');
    if (btn) { btn.disabled = true; btn.textContent = isDraft ? 'Saving…' : 'Uploading…'; }

    const r = await apiForm('/api/artworks', fd);

    if (btn) { btn.disabled = false; btn.textContent = isDraft ? 'Draft' : 'Upload'; }

    if (r.id) {
      toast(isDraft ? 'Draft saved!' : 'Uploaded!', 'success');
      setTimeout(() => location.href = isDraft ? `/profile.html?id=${u.id}` : '/', 1000);
    } else {
      showError('upload-error', r.error || 'Upload failed');
    }
  }

  document.getElementById('upload-form').addEventListener('submit', e => {
    e.preventDefault(); submitArtwork(false);
  });
  document.getElementById('draft-btn').addEventListener('click', () => submitArtwork(true));
}

async function initEdit() {
  const u = Auth.get();
  if (!u) { location.href = '/login.html'; return; }
  renderHeader();

  const params = new URLSearchParams(location.search);
  const artId  = parseInt(params.get('id'));
  if (!artId)  { location.href = '/'; return; }

  const a = await api('GET', `/api/artworks/${artId}`);
  if (a.error || a.user_id !== u.id) {
    toast('Access denied', 'error');
    setTimeout(() => location.href = '/', 1000);
    return;
  }

  document.getElementById('title').value       = a.title       || '';
  document.getElementById('description').value = a.description || '';
  document.getElementById('tags').value        = a.tags        || '';

  let selectedCategory = a.category || '';
  document.querySelectorAll('.cat-chip').forEach(chip => {
    if (chip.dataset.cat === selectedCategory) chip.classList.add('selected');
    chip.addEventListener('click', () => {
      document.querySelectorAll('.cat-chip').forEach(c => c.classList.remove('selected'));
      chip.classList.add('selected');
      selectedCategory = chip.dataset.cat;
    });
  });

  if (a.image_url) {
    const preview = document.getElementById('img-preview');
    if (preview) {
      preview.src = `/uploads/${a.image_url}`;
      preview.style.display = 'block';
      const drop = document.getElementById('drop-zone');
      if (drop) drop.style.display = 'none';
    }
  }

  let selectedFile = null;
  const drop      = document.getElementById('drop-zone');
  const fileInput = document.getElementById('file-input');
  const preview2  = document.getElementById('img-preview');

  drop?.addEventListener('click', () => fileInput.click());
  drop?.addEventListener('dragover',  e => { e.preventDefault(); drop.classList.add('drag-over'); });
  drop?.addEventListener('dragleave', () => drop.classList.remove('drag-over'));
  drop?.addEventListener('drop', e => {
    e.preventDefault(); drop.classList.remove('drag-over');
    if (e.dataTransfer.files[0]) setFile(e.dataTransfer.files[0]);
  });
  fileInput?.addEventListener('change', () => { if (fileInput.files[0]) setFile(fileInput.files[0]); });

  function setFile(f) {
    if (!f.type.startsWith('image/')) { toast('Only image files allowed', 'error'); return; }
    if (f.size > 10 * 1024 * 1024)   { toast('Max 10 MB', 'error'); return; }
    selectedFile = f;
    const reader = new FileReader();
    reader.onload = ev => {
      if (preview2) { preview2.src = ev.target.result; preview2.style.display = 'block'; }
      if (drop)     drop.style.display = 'none';
    };
    reader.readAsDataURL(f);
  }

  const tagsInput  = document.getElementById('tags');
  const tagPreview = document.getElementById('tag-preview');
  if (tagsInput && tagPreview) {
    const initTags = (a.tags || '').split(',').map(t => t.trim()).filter(Boolean);
    tagPreview.innerHTML = initTags.map(t => `<span class="tag-pill">${escHtml(t)}</span>`).join('');
    tagsInput.addEventListener('input', () => {
      const tags = tagsInput.value.split(',').map(t => t.trim()).filter(Boolean);
      tagPreview.innerHTML = tags.map(t => `<span class="tag-pill">${escHtml(t)}</span>`).join('');
    });
  }

  async function submitEdit(isDraft) {
    const title = document.getElementById('title').value.trim();
    const desc  = document.getElementById('description').value.trim();
    const tags  = document.getElementById('tags').value.trim();

    clearErrors('upload-error');
    if (!title) { showError('upload-error', 'Title is required'); return; }

    const fd = new FormData();
    fd.append('title',       title);
    fd.append('description', desc);
    fd.append('category',    selectedCategory);
    fd.append('tags',        tags);
    fd.append('is_draft',    isDraft ? '1' : '0');
    if (selectedFile) fd.append('image', selectedFile);

    const btn = isDraft
      ? document.getElementById('draft-btn')
      : document.querySelector('#upload-form [type=submit]');
    if (btn) { btn.disabled = true; btn.textContent = 'Saving…'; }

    const r = await apiFormPut(`/api/artworks/${artId}`, fd);

    if (btn) { btn.disabled = false; btn.textContent = isDraft ? 'Save as Draft' : 'Save Changes'; }

    if (r.id) {
      toast('Saved!', 'success');
      setTimeout(() => location.href = `/profile.html?id=${u.id}`, 1000);
    } else {
      showError('upload-error', r.error || 'Save failed');
    }
  }

  document.getElementById('upload-form').addEventListener('submit', e => {
    e.preventDefault(); submitEdit(false);
  });
  document.getElementById('draft-btn')?.addEventListener('click', () => submitEdit(true));
}

async function initCollections() {
  const u = Auth.get();
  if (!u) { location.href = '/login.html'; return; }
  renderHeader();
  await loadCollections(u.id);
}

async function loadCollections(uid) {
  const grid = document.getElementById('collections-grid');
  if (!grid) return;
  grid.innerHTML = `<div class="gallery-loading"><div class="spinner"></div></div>`;
  const cols = await api('GET', `/api/collections/${uid}`);
  const u    = Auth.get();

  if (!Array.isArray(cols) || !cols.length) {
    grid.innerHTML = `
      <div class="new-col-btn" onclick="document.getElementById('new-col-modal').classList.add('open')">
        <span style="font-size:24px">+</span> New Collection
      </div>
      <div class="empty-state" style="grid-column:1/-1">
        <div style="font-size:36px;margin-bottom:8px">📁</div>
        <div>No collections yet</div>
      </div>`;
    return;
  }

  const cards = cols.map(c => `
    <div class="col-card" onclick="openCollection(${c.id})" style="cursor:pointer">
      <div class="col-card-header">
        <div class="col-card-title">📁 ${escHtml(c.title)}</div>
        ${c.is_private
          ? '<span class="tag-pill" style="font-size:11px">🔒 Private</span>'
          : '<span class="tag-pill" style="font-size:11px;background:#e8f5e9;color:#2e7d32">🌍 Public</span>'}
      </div>
      <div class="col-card-desc">${escHtml(c.description || '')}</div>
      <div class="col-card-meta">${formatDate(c.created_at)}</div>
      ${u && u.id === c.user_id ? `
        <div style="margin-top:12px" onclick="event.stopPropagation()">
          <button class="btn btn-danger" onclick="deleteCollection(${c.id})" style="padding:6px 14px;font-size:12px">Delete</button>
        </div>` : ''}
    </div>`).join('');

  grid.innerHTML = `
    <div class="new-col-btn" onclick="document.getElementById('new-col-modal').classList.add('open')">
      <span style="font-size:24px">+</span> New Collection
    </div>
    ${cards}`;
}

async function openCollection(colId) {
  const cols = await api('GET', `/api/collections/${Auth.get()?.id || 0}`);
  const col  = Array.isArray(cols) ? cols.find(c => c.id === colId) : null;
  const items = await api('GET', `/api/collection-items/${colId}`);

  const modal = document.getElementById('col-view-modal');
  if (!modal) return;
  document.getElementById('col-view-title').textContent = col ? col.title : 'Collection';
  const body = document.getElementById('col-view-body');

  if (!Array.isArray(items) || !items.length) {
    body.innerHTML = '<div style="color:#aaa;padding:20px;text-align:center">No artworks in this collection yet.<br>Open an artwork and click "Add to collection".</div>';
  } else {
    body.innerHTML = `<div class="art-grid" style="padding:0">
      ${items.map(a => `<div data-art="${a.id}" class="art-card-wrap">${artCard(a)}</div>`).join('')}
    </div>`;
  }
  modal.classList.add('open');
}

async function createCollection() {
  const u     = Auth.get();
  const title = document.getElementById('col-title').value.trim();
  const desc  = document.getElementById('col-desc').value.trim();
  const priv  = document.getElementById('col-private').checked;
  const errEl = document.getElementById('col-error');

  if (errEl) { errEl.textContent = ''; errEl.style.display = 'none'; }
  if (!title) {
    if (errEl) { errEl.textContent = 'Title is required'; errEl.style.display = 'block'; }
    return;
  }
  if (title.length > 255) {
    if (errEl) { errEl.textContent = 'Title too long'; errEl.style.display = 'block'; }
    return;
  }

  const r = await api('POST', '/api/collections', { title, description: desc, is_private: priv });
  if (r.id) {
    document.getElementById('new-col-modal').classList.remove('open');
    document.getElementById('col-title').value = '';
    document.getElementById('col-desc').value  = '';
    document.getElementById('col-private').checked = false;
    toast('Collection created!', 'success');
    loadCollections(u.id);
  } else {
    if (errEl) { errEl.textContent = r.error || 'Failed'; errEl.style.display = 'block'; }
  }
}

async function deleteCollection(id) {
  if (!confirm('Delete this collection?')) return;
  const r = await api('DELETE', `/api/collections/${id}`);
  if (r.error) { toast(r.error, 'error'); return; }
  toast('Deleted!');
  loadCollections(Auth.get().id);
}

async function initAdmin() {
  const u = Auth.get();
  if (!u || u.role !== 'admin') { location.href = '/'; return; }
  renderHeader();
  showAdminTab('users');
}

async function showAdminTab(tab) {
  document.querySelectorAll('.admin-tab').forEach(t =>
    t.classList.toggle('active', t.dataset.tab === tab));
  const content = document.getElementById('admin-content');

  if (tab === 'users') {
    const users = await api('GET', '/api/admin/users');
    if (!Array.isArray(users)) { content.innerHTML = '<div style="color:#aaa">Error loading users</div>'; return; }
    content.innerHTML = `
      <table class="admin-table">
        <thead><tr><th>ID</th><th>Username</th><th>Email</th><th>Role</th><th>Joined</th><th>Actions</th></tr></thead>
        <tbody>
          ${users.map(u => `
            <tr>
              <td>${u.id}</td>
              <td><a href="/profile.html?id=${u.id}" style="color:#a4233a;font-weight:600">@${escHtml(u.username)}</a></td>
              <td>${escHtml(u.email)}</td>
              <td><span style="color:${u.role==='admin'?'#a4233a':u.role==='blocked'?'#999':'#555'};font-weight:600">${u.role}</span></td>
              <td>${formatDate(u.created_at)}</td>
              <td style="display:flex;gap:8px;flex-wrap:wrap">
                <button class="btn btn-secondary" style="padding:5px 12px;font-size:12px"
                  onclick="adminBlock(${u.id})">${u.role==='blocked'?'Unblock':'Block'}</button>
                <button class="btn btn-danger" style="padding:5px 12px;font-size:12px"
                  onclick="adminDeleteUser(${u.id})">Delete</button>
              </td>
            </tr>`).join('')}
        </tbody>
      </table>`;
  } else {
    const arts = await api('GET', '/api/artworks');
    if (!Array.isArray(arts)) { content.innerHTML = '<div style="color:#aaa">Error loading artworks</div>'; return; }
    content.innerHTML = `
      <table class="admin-table">
        <thead><tr><th>ID</th><th>Title</th><th>Author</th><th>Category</th><th>Likes</th><th>Draft</th><th>Actions</th></tr></thead>
        <tbody>
          ${arts.map(a => `
            <tr>
              <td>${a.id}</td>
              <td>${escHtml(a.title)}</td>
              <td>@${escHtml(a.author_name)}</td>
              <td>${escHtml(a.category)}</td>
              <td>♥ ${a.likes_count}</td>
              <td>${a.is_draft ? '✓' : '—'}</td>
              <td>
                <button class="btn btn-danger" style="padding:5px 12px;font-size:12px"
                  onclick="adminDeleteArt(${a.id})">Delete</button>
              </td>
            </tr>`).join('')}
        </tbody>
      </table>`;
  }
}

async function adminBlock(id) {
  if (!confirm('Toggle block for this user?')) return;
  await api('POST', `/api/admin/block/${id}`);
  toast('Done'); showAdminTab('users');
}
async function adminDeleteUser(id) {
  if (!confirm('Delete this user and all their data?')) return;
  await api('DELETE', `/api/admin/users/${id}`);
  toast('User deleted'); showAdminTab('users');
}
async function adminDeleteArt(id) {
  if (!confirm('Delete this artwork?')) return;
  await api('DELETE', `/api/admin/artworks/${id}`);
  toast('Artwork deleted'); showAdminTab('artworks');
}

document.addEventListener('DOMContentLoaded', () => {
  const p = location.pathname;
  if      (p === '/' || p.endsWith('index.html'))   initIndex();
  else if (p.endsWith('login.html'))                 initLogin();
  else if (p.endsWith('register.html'))              initRegister();
  else if (p.endsWith('profile.html'))               initProfile();
  else if (p.endsWith('upload.html'))                initUpload();
  else if (p.endsWith('edit.html'))                  initEdit();
  else if (p.endsWith('collections.html'))           initCollections();
  else if (p.endsWith('collection.html'))            initCollections();
  else if (p.endsWith('admin.html'))                 initAdmin();
});
