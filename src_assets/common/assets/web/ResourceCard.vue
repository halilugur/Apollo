<template>
    <section class="card">
        <div class="card-header">
            <i class="fas fa-book"></i>
            <h2>{{ $t('resource_card.resources') }}</h2>
        </div>
        <ul class="ap-links">
            <li>
                <a href="https://github.com/ClassicOldSong/Apollo/discussions" target="_blank" rel="noopener">
                    <i class="fab fa-github"></i>
                    <span>{{ $t('resource_card.github_discussions') }}</span>
                    <i class="fas fa-arrow-up-right-from-square"></i>
                </a>
            </li>
            <li>
                <a href="https://github.com/ClassicOldSong/Apollo/wiki" target="_blank" rel="noopener">
                    <i class="fab fa-github"></i>
                    <span>{{ $t('resource_card.github_wiki') }}</span>
                    <i class="fas fa-arrow-up-right-from-square"></i>
                </a>
            </li>
            <li>
                <a href="https://github.com/ClassicOldSong/Apollo/wiki/Stuttering-Clinic" target="_blank" rel="noopener">
                    <i class="fab fa-github"></i>
                    <span>{{ $t('resource_card.github_stuttering_clinic') }}</span>
                    <i class="fas fa-arrow-up-right-from-square"></i>
                </a>
            </li>
        </ul>
    </section>
    <!-- Legal -->
    <section class="card">
        <div class="card-header">
            <i class="fas fa-scale-balanced"></i>
            <h2>{{ $t('resource_card.legal') }}</h2>
        </div>
        <div class="card-body pb-0 ap-card-lead">{{ $t('resource_card.legal_desc') }}</div>
        <ul class="ap-links">
            <li>
                <a href="https://github.com/ClassicOldSong/Apollo/blob/master/LICENSE" target="_blank" rel="noopener">
                    <i class="fas fa-file-lines"></i>
                    <span>{{ $t('resource_card.license') }}</span>
                    <i class="fas fa-arrow-up-right-from-square"></i>
                </a>
            </li>
            <li>
                <a href="https://github.com/ClassicOldSong/Apollo/blob/master/NOTICE" target="_blank" rel="noopener">
                    <i class="fas fa-circle-exclamation"></i>
                    <span>{{ $t('resource_card.third_party_notice') }}</span>
                    <i class="fas fa-arrow-up-right-from-square"></i>
                </a>
            </li>
        </ul>
    </section>
</template>
