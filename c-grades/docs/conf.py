"""Sphinx configuration of the c-grades documentation.

The API reference is produced by Doxygen (XML) and displayed with breathe.
`make docs` runs Doxygen first; when Sphinx is run alone (for example by
Read the Docs) this file runs Doxygen itself.
"""

import os
import subprocess

here = os.path.dirname(os.path.abspath(__file__))
root = os.path.dirname(here)

project = "c-grades"
copyright = "2026, the c-grades team"
author = "the c-grades team"
release = "1.0.0"

extensions = ["sphinx.ext.todo"]
exclude_patterns = ["_build", "README.rst"]
templates_path = []
language = "en"

# Doxygen output (XML), produced by `make docs`, or here when missing.
doxygen_output = os.environ.get(
    "DOXYGEN_OUTPUT_DIR", os.path.join(here, "_build", "doxygen")
)
if not os.path.isfile(os.path.join(doxygen_output, "xml", "index.xml")):
    os.makedirs(doxygen_output, exist_ok=True)
    env = dict(os.environ, DOXYGEN_OUTPUT_DIR=doxygen_output)
    try:
        subprocess.run(
            ["doxygen", os.path.join(root, "src", "Doxyfile")],
            cwd=os.path.join(root, "src"),
            env=env,
            check=False,
        )
    except OSError:
        pass

try:
    import breathe  # noqa: F401

    extensions.append("breathe")
    breathe_projects = {"grades": os.path.join(doxygen_output, "xml")}
    breathe_default_project = "grades"
    breathe_domain_by_extension = {"h": "c", "c": "c"}
except ImportError:
    pass

primary_domain = "c"
highlight_language = "c"

try:
    import sphinx_rtd_theme  # noqa: F401

    html_theme = "sphinx_rtd_theme"
except ImportError:
    html_theme = "alabaster"
html_title = "c-grades documentation"
