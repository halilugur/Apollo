<script setup>
import { loadAutoTheme, setupThemeToggleListener } from './theme'
import { onMounted } from 'vue'

onMounted(() => {
  loadAutoTheme()
  setupThemeToggleListener()
})
</script>

<template>
  <div class="dropdown bd-mode-toggle">
    <button class="ap-icon-btn"
            id="bd-theme"
            type="button"
            aria-expanded="false"
            data-bs-toggle="dropdown"
            :title="$t('navbar.toggle_theme')"
            :aria-label="$t('navbar.toggle_theme')">
      <span class="theme-icon-active"><i class="fa-solid fa-circle-half-stroke"></i></span>
      <span id="bd-theme-text" class="visually-hidden">{{ $t('navbar.toggle_theme') }}</span>
    </button>
    <ul class="dropdown-menu dropdown-menu-end" aria-labelledby="bd-theme-text">
      <li>
        <button type="button" class="dropdown-item d-flex align-items-center gap-2" data-bs-theme-value="light" aria-pressed="false">
          <i class="fa-solid fa-fw fa-sun"></i>
          {{ $t('navbar.theme_light') }}
        </button>
      </li>
      <li>
        <button type="button" class="dropdown-item d-flex align-items-center gap-2" data-bs-theme-value="dark" aria-pressed="false">
          <i class="fa-solid fa-fw fa-moon"></i>
          {{ $t('navbar.theme_dark') }}
        </button>
      </li>
      <li>
        <button type="button" class="dropdown-item d-flex align-items-center gap-2 active" data-bs-theme-value="auto" aria-pressed="true">
          <i class="fa-solid fa-fw fa-circle-half-stroke"></i>
          {{ $t('navbar.theme_auto') }}
        </button>
      </li>
    </ul>
  </div>
</template>
