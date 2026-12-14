from pkgutil import extend_path
__path__ = extend_path(__path__, __name__)

# Submodules that BitBake makes available in ${@...} expressions as
# forecr.<name>.<function>(d). See "addpylib" in conf/layer.conf.
BBIMPORTS = ["config"]
