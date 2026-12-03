const queues = new Map();

function withFileMutationQueue(path, fn) {
  const previous = queues.get(path) ?? Promise.resolve();
  const next = previous.then(fn, fn);
  queues.set(path, next.catch(() => {}));
  return next;
}

module.exports = { withFileMutationQueue };
