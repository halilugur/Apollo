/**
 * The GitHub repository this build belongs to: where its releases are published and
 * where its problems are reported.
 *
 * A fork that publishes its own builds sets VITE_RELEASE_REPOSITORY to "owner/name"
 * when it builds the interface. CMake does that from SUNSHINE_REPO_OWNER and
 * SUNSHINE_REPO_NAME, the same values the host uses for its own update check, so the
 * interface never offers the builds of another project as an update.
 */
export const upstreamRepository = 'Nonary/Vibepollo';

/**
 * Accept only a plain "owner/name". Anything else falls back to upstream, so a
 * malformed value cannot turn into a request to an unexpected address.
 */
export function resolveReleaseRepository(configured: unknown): string {
  const value = typeof configured === 'string' ? configured.trim() : '';
  return /^[A-Za-z0-9][A-Za-z0-9-]{0,38}\/(?!\.+$)[A-Za-z0-9._-]{1,100}$/.test(value)
    ? value
    : upstreamRepository;
}

// import.meta.env only exists in a Vite build; the script tests import this module from Node.
export const releaseRepository = resolveReleaseRepository(
  import.meta.env?.VITE_RELEASE_REPOSITORY,
);
export const repositoryUrl = `https://github.com/${releaseRepository}`;
export const releasesPageUrl = `${repositoryUrl}/releases`;
export const releasesApiUrl = `https://api.github.com/repos/${releaseRepository}/releases`;
export const newIssueUrl = `${repositoryUrl}/issues/new/choose`;
