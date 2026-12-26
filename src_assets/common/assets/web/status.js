/**
 * A snapshot of what the server is doing, shared by the page shell and the dashboard.
 * Both ask for it while the page loads, so the requests are made only once.
 */
let pending = null
let requestedAt = 0

async function getJson(url) {
  const response = await fetch(url, { credentials: 'include' })
  if (response.status === 401) {
    // The session is gone. Loading the page again makes the server send us to the sign-in page.
    location.reload()
  }
  if (!response.ok) {
    throw new Error(`${url} returned ${response.status}`)
  }
  return response.json()
}

/**
 * @param {number} maxAge Reuse the last answer when it is not older than this many milliseconds.
 * @returns {Promise<object>} The snapshot; rejected when the server cannot be reached.
 */
export function fetchServerStatus(maxAge = Infinity) {
  if (!pending || Date.now() - requestedAt > maxAge) {
    requestedAt = Date.now()
    const request = Promise.all([
      getJson('./api/config'),
      getJson('./api/apps'),
      getJson('./api/clients/list'),
    ]).then(([config, apps, clients]) => {
      const appList = (apps.apps || []).filter(app => app.uuid)
      const clientList = (clients.named_certs || []).map(client => ({
        name: client.name,
        uuid: client.uuid,
        perm: parseInt(client.perm, 10),
        connected: !!client.connected,
      }))

      return {
        version: config.version,
        platform: config.platform,
        // 0 means the driver is ready; null means this platform has no virtual display driver
        vdisplayStatus: config.vdisplayStatus === undefined ? null : Number(config.vdisplayStatus),
        config,
        hostName: apps.host_name || config.sunshine_name || '',
        apps: appList,
        // An app stays "running" while its session is paused, so this alone does not mean streaming
        runningApp: apps.current_app ? (appList.find(app => app.uuid === apps.current_app) || { uuid: apps.current_app, name: '' }) : null,
        clients: clientList,
        connectedClients: clientList.filter(client => client.connected),
      }
    })

    // Do not hold on to a failure, the next caller should try again
    request.catch(() => {
      if (pending === request) {
        pending = null
      }
    })

    pending = request
  }

  return pending
}

/**
 * Split the log into entries. An entry starts with a timestamp and may span several lines.
 * @param {string} text The log as returned by the server.
 * @returns {{timestamp: string, time: string, level: string, text: string}[]}
 */
export function parseLogs(text) {
  if (!text) {
    return []
  }

  const parts = text.split(/^\[(\d{4}-\d{2}-\d{2} \d{2}:\d{2}:\d{2}\.\d{3})]: /m)
  const entries = []
  for (let i = 1; i + 1 < parts.length; i += 2) {
    const body = parts[i + 1].replace(/\s+$/, '')
    const match = body.match(/^(\w+): ?/)
    entries.push({
      timestamp: parts[i],
      time: parts[i].substring(11, 19),
      level: match ? match[1] : '',
      text: match ? body.substring(match[0].length) : body,
    })
  }

  return entries
}
