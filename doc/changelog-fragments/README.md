# Changelog fragments

A pull request does not edit `doc/changelog.md`. It adds its entries here,
one file for each section of the changelog it adds to, so pull requests that
are open at the same time never change the same lines.

Name each file for the section and the branch:

| Prefix | Section in `changelog.md` |
| --- | --- |
| `feature-` | New Features & Enhancements |
| `fix-` | Bug Fixes |
| `build-` | Build, Testing & Documentation |

For example, `feature-dmk-track-length-hfe.md` and
`fix-dmk-track-length-hfe.md`. The file holds only the bullets, written as
they will appear in the changelog:

```
* **HFE images**: `libdiskimage` reads, writes and creates HFE version 1 images ... (`#143`).
```

To change an entry, edit its fragment. When a release is made,
`doc/collect-changelog.sh` adds every fragment to the `[Unreleased]` section
of `doc/changelog.md`, oldest first, and deletes the fragments (see
`doc/toolshed_release.md`).
