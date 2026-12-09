"""Picks the installed backend. Set QSIMU_BACKEND to choose one explicitly."""

import importlib
import os

import pytest

# A student's backend installs as qsimu.backend, the reference one as qsimu.sv.
CANDIDATES = ("qsimu.backend", "qsimu.sv")


def _backend_module():
    named = os.environ.get("QSIMU_BACKEND")
    if named:
        return importlib.import_module(named)

    for candidate in CANDIDATES:
        try:
            return importlib.import_module(candidate)
        except ImportError:
            continue

    raise ImportError(
        "No qsimu backend installed: expected one of "
        + ", ".join(CANDIDATES)
        + ", or QSIMU_BACKEND pointing at one."
    )


@pytest.fixture(scope="session")
def qpu_type():
    """The backend's Qpu class."""
    return _backend_module().Qpu


@pytest.fixture
def qpu(qpu_type):
    """A fresh qpu, default-configured."""
    return qpu_type()
