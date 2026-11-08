#!/usr/bin/env python3
"""View one local-space 3DX object, or save a PNG/OBJ without opening a window."""
import argparse
from pathlib import Path
from mesh3dx import read_meshes


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('model', type=Path)
    parser.add_argument('--object', type=int, default=0, dest='object_index')
    parser.add_argument('--png', type=Path)
    parser.add_argument('--obj', type=Path)
    args = parser.parse_args()
    try:
        model = read_meshes(args.model.read_bytes())
        if not 0 <= args.object_index < len(model['meshes']):
            raise ValueError('object index out of range')
        mesh = model['meshes'][args.object_index]
        if mesh['shared']:
            raise ValueError('shared object: mesh resolution not implemented')
        if not mesh['vertices']:
            raise ValueError('object has no vertices')
    except (OSError, ValueError) as error:
        parser.error(str(error))
    vertices = mesh['vertices']
    faces = mesh['triangles'] + mesh['quads']
    if args.obj:
        with args.obj.open('x') as out:
            out.write('# Messiah local-space geometry; no materials or transforms\n')
            for v in vertices:
                out.write('v ' + ' '.join(format(x, '.9g') for x in v) + '\n')
            for face in faces:
                out.write('f ' + ' '.join(str(i + 1) for i in face) + '\n')
    if args.png or not args.obj:
        import matplotlib
        if args.png:
            matplotlib.use('Agg')
        import matplotlib.pyplot as plt
        from mpl_toolkits.mplot3d.art3d import Poly3DCollection
        fig = plt.figure(figsize=(10, 8))
        ax = fig.add_subplot(projection='3d')
        polygons = [[vertices[i] for i in face] for face in faces]
        ax.add_collection3d(Poly3DCollection(polygons, facecolors='#6998bd',
                                           edgecolors='#203648', linewidths=0.5, alpha=0.6))
        bounds = [(min(v[i] for v in vertices), max(v[i] for v in vertices)) for i in range(3)]
        radius = max(hi - lo for lo, hi in bounds) / 2 or 1
        for setter, (lo, hi) in zip([ax.set_xlim, ax.set_ylim, ax.set_zlim], bounds):
            center = (lo + hi) / 2
            setter(center - radius, center + radius)
        ax.set_box_aspect((1, 1, 1))
        ax.set_xlabel('X'); ax.set_ylabel('Y'); ax.set_zlabel('Z')
        ax.set_title(f'{args.model.name} / object {args.object_index}: {mesh["name"]}\n'
                     'Local-space geometry — no textures, lighting or scene transforms')
        fig.tight_layout()
        if args.png:
            with args.png.open('xb') as out:
                fig.savefig(out, format='png', dpi=140)
        else:
            plt.show()
        plt.close(fig)
    print(f'{len(vertices)} vertices, {len(mesh["triangles"])} triangles, {len(mesh["quads"])} quads')


if __name__ == '__main__':
    main()
