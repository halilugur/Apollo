import assert from 'node:assert/strict';
import { test } from 'node:test';
import {
  newIssueUrl,
  releaseRepository,
  releasesApiUrl,
  releasesPageUrl,
  resolveReleaseRepository,
  upstreamRepository,
} from '../utils/release-source.ts';

test('a build without a configured repository uses upstream', () => {
  // The script tests run outside Vite, so nothing is configured here.
  assert.equal(releaseRepository, upstreamRepository);
  assert.equal(releasesApiUrl, 'https://api.github.com/repos/Nonary/Vibepollo/releases');
  assert.equal(releasesPageUrl, 'https://github.com/Nonary/Vibepollo/releases');
  assert.equal(newIssueUrl, 'https://github.com/Nonary/Vibepollo/issues/new/choose');
});

test('a fork is taken as configured', () => {
  assert.equal(resolveReleaseRepository('someone/Apollo'), 'someone/Apollo');
  assert.equal(resolveReleaseRepository('  some-org/my.fork_2  '), 'some-org/my.fork_2');
});

test('anything that is not a plain owner/name falls back to upstream', () => {
  for (const value of [
    undefined,
    null,
    42,
    '',
    'Apollo',
    'owner/',
    '/name',
    'owner/name/extra',
    'owner/name?per_page=1',
    'owner/name#fragment',
    '../other/place',
    'evil.example/..',
    'owner/..',
    'owner/.',
    '-owner/name',
    'own er/name',
    'https://example.com/owner/name',
    'owner@host/name',
  ]) {
    assert.equal(resolveReleaseRepository(value), upstreamRepository, String(value));
  }
});
