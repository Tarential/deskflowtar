# Agent guidelines

This is a solo personal fork of Deskflow. There are no reviewers or pull requests.

## Git workflow

- `master` is the only main branch. There is no `main`.
- When work is done, commit it, merge it into `master`, and push `master` to both remotes:
  `origin` (tarential.com) and `github` (GitHub). Don't stop at a feature branch or open a pull
  request.
- Fetch both remotes before pushing; other machines push here too. If `master` has diverged,
  merge rather than force-push.
- Short-lived branches are fine while working, but always finish by merging to `master` and pushing.

## Documentation

- Keep the "Features in this fork" section of `README.md` up to date whenever fork-specific
  functionality is added or changed.
- Use generic hostnames and addresses in examples, not real machine names or LAN IPs.
