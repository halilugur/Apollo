<template>
    <section class="card">
        <div class="card-header">
            <i class="fas fa-mobile-screen-button"></i>
            <h2>{{ $t('client_card.clients') }}</h2>
        </div>
        <div class="card-body pb-0 ap-card-lead">{{ $t('client_card.clients_desc') }}</div>
        <ul class="ap-links">
            <li v-for="{ platform, icon, name, link } of clients" :key="platform">
                <a :href="link || undefined" :class="{ disabled: !link }" target="_blank" rel="noopener">
                    <i :class="icon"></i>
                    <span><strong>{{ platform }}</strong> · {{ name }}</span>
                    <i class="fas fa-arrow-up-right-from-square" v-if="link"></i>
                </a>
            </li>
        </ul>
        <div class="card-footer ap-card-lead small">{{ $t('client_card.generic_moonlight_clients_desc') }}</div>
    </section>
</template>

<script setup>
    const clients = [
        {
            platform: 'Android',
            icon: 'fa-brands fa-android',
            name: 'Artemis',
            link: 'https://github.com/ClassicOldSong/moonlight-android'
        },
        {
            platform: 'iOS',
            icon: 'fa-brands fa-apple',
            name: 'Coming soon...',
            link: ''
        },
        {
            platform: 'Desktop',
            icon: 'fa-solid fa-desktop',
            name: 'Coming soon...',
            link: ''
        }
    ]
</script>
