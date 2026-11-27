import os


def can_build(env, platform):
    return True


def get_opts(platform):
    workspace_root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    default_object_dir = os.path.join(workspace_root, ".spx-build", "gdmodules", "obj")

    return [
        (
            "gdmodules_object_dir",
            "Directory used for gdmodules object files.",
            default_object_dir,
        ),
    ]


def configure(env):
    pass
