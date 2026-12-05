MSigScout
=========

.. image:: doc/screenshot.png

A simple logic analyzer GUI using sigrok for accessing devices
licensed according to GPL3.

Written by Johan Henriksson johan[a]dexar.se.

Dependencies
============


Make sure that you have all dependencies installed.

On Debian/Ubuntu/Mint:

.. code-block:: bash

    sudo apt install libsigrok-dev libzip-dev doxygen

Build and install
=================

Download and build dependencies:

.. code-block:: bash

    ./install_deps.sh

then build and install MSigScout

.. code-block:: bash

    make
    sudo make install



