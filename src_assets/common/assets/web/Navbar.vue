<template>
  <aside class="ap-sidebar" :class="{ open: menuOpen }">
    <a class="ap-brand" href="./" title="Apollo">
      <span class="ap-brand-mark"><img src="/images/logo-apollo-45.png" alt=""></span>
      <span>
        <span class="ap-brand-name">Apollo</span>
        <span class="ap-brand-version" v-if="status">v{{ status.version }}</span>
      </span>
    </a>
    <nav class="ap-nav" :aria-label="$t('navbar.navigation')">
      <template v-for="group in groups" :key="group.id">
        <div class="ap-nav-label" v-if="group.label">{{ $t(group.label) }}</div>
        <a v-for="item in group.items"
           :key="item.id"
           class="ap-nav-link"
           :class="{ active: item.id === currentId }"
           :href="item.href"
           :aria-current="item.id === currentId ? 'page' : undefined">
          <i :class="item.icon"></i>
          <span>{{ $t(item.label) }}</span>
          <span class="ap-nav-badge" v-if="item.id === 'clients' && connectedCount" data-state="live">{{ connectedCount }}</span>
        </a>
      </template>
    </nav>
    <div class="ap-sidebar-foot" v-if="status && status.hostName">
      {{ $t('navbar.host') }}
      <strong>{{ status.hostName }}</strong>
    </div>
  </aside>
  <div class="ap-backdrop" v-if="menuOpen" @click="menuOpen = false"></div>
  <header class="ap-topbar">
    <button type="button"
            class="ap-icon-btn ap-menu-btn"
            :aria-label="$t('navbar.menu')"
            :aria-expanded="menuOpen"
            @click="menuOpen = !menuOpen">
      <i class="fas fa-bars"></i>
    </button>
    <div class="ap-crumbs">
      <span>Apollo</span>
      <i class="fas fa-chevron-right"></i>
      <strong>{{ $t(currentItem.label) }}</strong>
    </div>
    <div class="ap-topbar-end">
      <a class="ap-pill" data-state="warn" href="./" v-if="driverProblem">
        <span class="ap-dot"></span>
        <span>{{ $t('navbar.driver_problem') }}</span>
      </a>
      <span class="ap-pill" :data-state="streamState" v-if="status">
        <span class="ap-dot"></span>
        <span>{{ streamText }}</span>
      </span>
      <ThemeToggle/>
    </div>
  </header>
</template>

<script>
import ThemeToggle from './ThemeToggle.vue'
import { fetchServerStatus } from './status'

const groups = [
  {
    id: 'overview',
    items: [
      { id: 'dashboard', page: '', href: './', icon: 'fas fa-gauge-high', label: 'navbar.dashboard' },
    ],
  },
  {
    id: 'stream',
    label: 'navbar.group_stream',
    items: [
      { id: 'apps', page: 'apps', href: './apps', icon: 'fas fa-layer-group', label: 'navbar.applications' },
      { id: 'clients', page: 'pin', href: './pin', icon: 'fas fa-tablet-screen-button', label: 'navbar.clients' },
    ],
  },
  {
    id: 'system',
    label: 'navbar.group_system',
    items: [
      { id: 'config', page: 'config', href: './config', icon: 'fas fa-sliders', label: 'navbar.configuration' },
      { id: 'password', page: 'password', href: './password', icon: 'fas fa-key', label: 'navbar.password' },
      { id: 'troubleshooting', page: 'troubleshooting', href: './troubleshooting', icon: 'fas fa-screwdriver-wrench', label: 'navbar.troubleshoot' },
    ],
  },
]

const items = groups.flatMap(group => group.items)

export default {
  components: { ThemeToggle },
  data() {
    // The page is the last part of the path, whatever the UI is mounted under
    const page = document.location.pathname.replace(/\/+$/, '').split('/').pop().replace(/\.html$/, '')
    const currentItem = items.find(item => item.page === page) || items[0]

    return {
      groups,
      currentItem,
      currentId: currentItem.id,
      menuOpen: false,
      status: null,
      refreshTimer: null,
    }
  },
  computed: {
    connectedCount() {
      return this.status ? this.status.connectedClients.length : 0
    },
    streamState() {
      return this.connectedCount ? 'live' : 'idle'
    },
    streamText() {
      const app = this.status.runningApp
      const name = app && app.name ? ' · ' + app.name : ''
      if (this.connectedCount) {
        return this.$t('navbar.status_streaming') + name
      }
      if (app) {
        return this.$t('navbar.status_paused') + name
      }
      return this.$t('navbar.status_idle')
    },
    driverProblem() {
      return !!this.status && this.status.platform === 'windows' && this.status.vdisplayStatus !== null && this.status.vdisplayStatus !== 0
    },
  },
  mounted() {
    document.title = `${this.$t(this.currentItem.label)} · Apollo`
    this.refresh(Infinity)
    this.refreshTimer = setInterval(() => {
      if (!document.hidden) {
        this.refresh(10000)
      }
    }, 15000)
    document.addEventListener('keydown', this.onKeydown)
  },
  beforeUnmount() {
    clearInterval(this.refreshTimer)
    document.removeEventListener('keydown', this.onKeydown)
  },
  methods: {
    refresh(maxAge) {
      fetchServerStatus(maxAge)
        .then(status => this.status = status)
        .catch(e => console.error('Failed to load the server status', e))
    },
    onKeydown(event) {
      if (event.key === 'Escape') {
        this.menuOpen = false
      }
    },
  },
}
</script>
