#!/usr/bin/env python3
"""Refresh the offline native Store data from a complete, pinned official checkout.

The build never downloads anything; review this generated snapshot in the PR.
Do not execute community app JavaScript. The Store's own chronological collector
is used only from the pinned, clean official Store checkout.
"""
import argparse
import json
from pathlib import Path
import re
import runpy
import subprocess
import unicodedata


def git(repo, *args):
    return subprocess.check_output(['git', '-C', str(repo), *args])


def cpp(s):
    return json.dumps(s, ensure_ascii=False)


def display(s):
    return ''.join(c for c in unicodedata.normalize('NFKD', s) if not unicodedata.combining(c))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('checkout', type=Path)
    parser.add_argument('commit', help='Full official Store main revision')
    parser.add_argument('--output', type=Path, default=Path(__file__).resolve().parents[1] / 'src/apps/app_store')
    args = parser.parse_args()
    root = args.checkout.resolve()
    if not re.fullmatch('[a-f0-9]{40}', args.commit):
        parser.error('Use a full pinned commit SHA')
    if git(root, 'remote', 'get-url', 'origin').decode().strip().lower() not in (
        'https://github.com/vincentteuben/pocketos-store.git', 'https://github.com/vincentteuben/pocketos-store'):
        parser.error('Official PocketOS-Store origin required')
    if git(root,'rev-parse','HEAD').decode().strip() != args.commit or git(root, 'status', '--porcelain', '--untracked-files=no'):
        parser.error('Checkout must be clean and at the pinned revision')
    # The canonical collector requires full history and accepts only regular
    # blobs in the current accepted apps tree. Never import an app module.
    source = runpy.run_path(str(root/'tools/chronicles.py'))
    commit, chapters = source['collect'](root, args.commit)
    apps = []
    licenses = []
    for path in git(root, 'ls-tree', '-r', '-z', '--name-only', commit, '--', 'apps').decode().split('\0'):
        if not re.fullmatch(r'apps/[a-z0-9][a-z0-9-]{1,62}[a-z0-9]/app\.json',path):
            continue
        app = json.loads(git(root, 'show', f'{commit}:{path}'))
        if app['id'] != path.split('/')[1]:
            raise ValueError(f'ID mismatch: {path}')
        if app['license'] != 'MIT':
            raise ValueError('Store currently requires MIT')
        if app['format'] != 'raith-web-v1':
            raise ValueError('Unknown format; review native compatibility explicitly')
        for k in ('id', 'name', 'author', 'version', 'description'):
            if not isinstance(app[k], str) or not app[k] or '\x00' in app[k] or len(app[k].encode()) > 2048:
                raise ValueError(f'Invalid {k}: {path}')
        apps.append(app)
        lic = git(root, 'show', f'{commit}:apps/{app["id"]}/LICENSE').decode()
        licenses.append(f'apps/{app["id"]}/LICENSE\n\n{lic}')
    if not apps or not chapters or len(apps) > 64 or len(chapters) > 128:
        raise ValueError('Snapshot requires 1–64 accepted apps, 1–128 chapters')
    if any(ch.app_id not in {a['id'] for a in apps} for ch in chapters):
        raise ValueError('Chapter missing catalogue entry')
    founder = git(root, 'show', f'{commit}:FOUNDER_MESSAGE.txt').decode().strip()
    lines = ['// Generated from accepted official PocketOS-Store main; do not hand-edit.',
             '// See tools/generate_store_snapshot.py and LICENSE.store-data.', '#pragma once', '#include <stddef.h>',
             'namespace pocketos_store_snapshot {', f'inline constexpr char revision[] = {cpp(commit)};',
             'struct App { const char* id; const char* name; const char* author; const char* version; const char* summary; const char* description; const char* format; };',
             'inline constexpr App apps[] = {']
    for a in apps:
        # Approved native card uses compact, factual display author/summary.
        is_riddim = a['id'] == 'mvdlinde74-two-islands-riddim'
        author = a['author']
        summary = 'Visual step sequencer' if is_riddim else a['description']
        lines.append('    {'+', '.join(cpp(x) for x in (a['id'],a['name'],author,a['version'],summary,a['description'],a['format']))+'},')
    lines += ['};', 'struct Chapter { const char* app_id; const char* title; const char* display_title; const char* body; size_t length; const char* acceptance_commit; };']
    for i, ch in enumerate(chapters):
        body = ch.body+'\n\n---\n\n'+founder+'\n'
        if len(body.encode())>32768 or '\x00' in body:
            raise ValueError('Chapter too large for bounded native reader')
        lines.append(f'inline constexpr char chapter_{i}[] =')
        lines += ['    '+cpp(line) for line in body.splitlines(keepends=True)]
        lines[-1] += ';'
    lines.append('inline constexpr Chapter chapters[] = {')
    for i, ch in enumerate(chapters):
        lines.append(f'    {{{cpp(ch.app_id)}, {cpp(ch.title)}, {cpp(display(ch.title))}, chapter_{i}, sizeof(chapter_{i})-1, {cpp(ch.commit)}}},')
    lines += ['};','inline constexpr size_t app_count = sizeof(apps)/sizeof(apps[0]);',
              'inline constexpr size_t chapter_count = sizeof(chapters)/sizeof(chapters[0]);','}']
    out=args.output; out.mkdir(parents=True, exist_ok=True)
    (out/'catalog_snapshot.h').write_text('\n'.join(lines)+'\n',encoding='utf-8')
    (out/'LICENSE.store-data').write_text('PocketOS Store author licenses (source revision '+commit+')\n\n'+'\n\n'.join(licenses),encoding='utf-8')


if __name__ == '__main__':
    main()
