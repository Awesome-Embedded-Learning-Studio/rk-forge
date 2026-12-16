"""Exercise repository paths without downloading or building a board image."""
import re
import sys
from pathlib import Path
from unittest.mock import patch

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'src'))

from forge.config.board import Board
from forge.config.project import Project
from forge.rootfs.buildroot import RootfsBuilder
from forge.rootfs.initramfs import InitramfsBuilder
from forge.rootfs.openwrt import OpenWrtBuilder
from forge.rootfs.stage import StageRootfs
from forge.rootfs.ubuntu import UbuntuRootfsBuilder
from sim import engine


def test_board_inputs():
    project = Project.from_yaml(ROOT)
    for name in ('aes', 'rk3568-atk', 'rk3588-topeet'):
        board = Board.from_yaml(name, root=ROOT)
        external = RootfsBuilder(board, project).br2_external
        config = (external / 'configs' / board.buildroot_defconfig).read_text()
        for path in re.findall(r'^BR2_ROOTFS_(?:POST_BUILD_SCRIPT|OVERLAY)="(.+)"', config, re.M):
            resolved = Path(path.replace('$(BR2_EXTERNAL_rkforge_PATH)', str(external)))
            assert resolved.is_absolute() and resolved.exists(), resolved
        if name == 'aes':
            boot = InitramfsBuilder(board, project)
            assert boot.ubiprog_src.is_file() and boot.init_src.is_file()
            assert OpenWrtBuilder(board, project).seed.is_file()
        if name == 'rk3588-topeet':
            assert UbuntuRootfsBuilder(board, project).pkg_list.is_file()


def test_ubuntu_stage_reentry(tmp_path):
    board = Board.from_yaml('rk3588-topeet', root=ROOT)
    stage = StageRootfs(board, Project.from_yaml(ROOT))
    with patch('forge.rootfs.stage.shutil.which', return_value='fakeroot'), \
            patch('forge.rootfs.stage.subprocess.run') as run:
        run.return_value.returncode = 0
        stage._rerun_under_fakeroot(tmp_path, 'ubuntu')
    argv = run.call_args.args[0]
    assert Path(argv[argv.index(sys.executable) + 1]).samefile(ROOT / 'src/forge/cli.py')


def test_simulator_root():
    assert engine.ROOT == ROOT
    assert (engine.ROOT / 'src/sim/qemu-sim-machines.patch').is_file()
