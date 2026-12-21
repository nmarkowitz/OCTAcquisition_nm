# OCTAcquisition

## Repeating movement TTL handshake

With **Swept Source Digitizer** selected and **External trigger** enabled, a
manually started recording remains armed for repeated movement requests:

- Idle/reset: movement output HIGH, acquisition output LOW.
- Request: movement holds its output LOW.
- Accepted/acquiring: acquisition drives its output HIGH.
- Complete: after the configured volume has been captured, acquisition drives
  its output LOW.
- Reset: movement returns its output HIGH; acquisition prepares a new file and
  waits for the next LOW request.

Pressing **Stop** ends the repeating session. An acquisition or recording error
also disables automatic re-arming and requires a new manual start.

## Recorded file names and filenames.csv

Data files are always written as `spectral_####.nii` (processed output as
`spectral_####_processed.nii`). A number is never reused in a dataset folder: the
next number follows the highest one on disk **or** in `filenames.csv`, so spectral
files of finished slices can be deleted to free space. Keep `filenames.csv`.

With **Tiles in Tiling 1** = N1 and **Tiles in Tiling 2** = N2, each slice holds N1
tiles of the first acquisition label (normal) followed by N2 tiles of the second
(tilted); then the next slice starts. N1 and N2 must match opticstream's
`grid_size_x_normal × grid_size_y` and `grid_size_x_tilted × grid_size_y` (or
`grid_size_y_tilted`), and the labels must be keys of its `acquisition_mosaic_map`.

`filenames.csv` gets one row per completed file:
`rawname,descname,number,slice,acq,tile,datetime,json,flags`. `descname` is the File Name
Template expanded for that tile, for example
`sub-I58_slab-01_acq-{acq}_tile-{tile:05d}_slice-{slice:04d}_OCT` gives
`sub-I58_slab-01_acq-normal0deg_tile-00001_slice-0001_OCT.nii`. It is a label for
finding raw files later; no file with that name is written. `{slice}` is the slice
number (it used to be an alias for `{tile}`).

`flags` is empty for a clean file. Otherwise it lists, separated by `;`, what went
wrong while recording it: `ring_overrun` (frames reused in the ring buffer before they
were written; both files of the tile), `processing_dropped_frames` (processing skipped
frames; processed file) or `map_frames_missing` (its maps were written with blank
frames; processed file). `map_frames_missing` can be added after the row was first
written, because maps finish later. Older `filenames.csv` files gain the empty column
on the next write.

Each manual Record continues after the last tile in `filenames.csv`, including after
Stop, an application restart, or deleted spectral files. **Start at Slice** (with
**Start Chunk**, the tile within that slice, counting Tiling 1 first) overrides that
once, for a new sample or a deliberate redo, and is cleared when recording starts.
With tilings configured, a folder without tile positions in `filenames.csv` refuses
to record until Start at Slice is set (1 for a new sample).

## tile_stats.csv

Each recorded tile also appends one row to `tile_stats.csv` in the dataset folder:
`number,rawname,datetime,tile_time_s,write_lag_s,private_memory_mib,active_map_processors,ring_overruns,processing_dropped_frames`.

- `tile_time_s` runs from Record (or re-arm) until every recorder has closed the tile; `write_lag_s` is the part after the source stopped (-1 if it never stopped first).
- `private_memory_mib` is OCT.exe's private memory. It should stay flat over a run; a steady climb points to a leak.
- `ring_overruns` counts frames whose ring slot was reused before a recorder wrote them, and `processing_dropped_frames` counts frames processing skipped when overloaded. Both should be 0; the first nonzero value in a session shows one warning.
- A tile whose maps were written with missing frames left blank also shows that warning once per session.
- The same problems are flagged per file in the `flags` column of `filenames.csv`.

`testing/write_benchmark/build_and_run.bat --output-dir <acquisition drive folder>` measures the same numbers with synthetic frames and no hardware.

This code is used alongside [Stages Software](https://github.com/CarolineMagnain/OCTStages) for movement of the sample.
Experimental images can then be post processed using [Analysis Software](https://github.com/CarolineMagnain/OCTAnalysis).
>This is the code currently in the PSTract instrument to aquire and process complex data.

#### _Requirements_
>Here is a non-comprehensive list of relevant libraries used and where to find some of the documentation.
- The code uses **#includes** for QT-specific libraries, so it must be compiled within QT-Creator.
- <a href="https://fftw.org/">_FFTW_</a> libraries
- <a href="https://niftilib.sourceforge.net/c_api_html/files.html">Niftiio</a> libraries 

## Building in Qt Creator

Open `src/OCT.pro` in Qt Creator and select a Qt 5.15.2 MSVC 64-bit kit. Use a shadow-build directory under the current checkout, such as `src/build/Desktop_Qt_5_15_2_MSVC2019_64bit-Release`, then run **Build > Run qmake** before building the Release configuration. Bundled NI, VTK, FFTW, NIfTI, zlib, and Sapera paths are resolved relative to `OCT.pro`, so the repository can be moved without editing those paths.


# Setting up a Git Repo and Cloning a Repository

## Generating a new SSH key if needed. 
Open a Terminal and Paste the text below, replacing the email used in the example with your GitHub email address.
*     ssh-keygen -t ed25519 -C "your_email@example.com"
When you're prompted to "Enter a file in which to save the key", you can press Enter to accept the default file location. Please note that if you created SSH keys previously, ssh-keygen may ask you to rewrite another key, in which case we recommend creating a custom-named SSH key. To do so, type the default file location and replace id_ALGORITHM with your custom key name and YOU with the Computer User Account Name.
*     /c/Users/YOU/.ssh/id_ALGORITHM
At the prompt, type a secure passphrase. 

## Adding your SSH key to the ssh-agent
In a new admin elevated PowerShell window, ensure the ssh-agent is running, and Start the ssh-agent in the background
*     Get-Service -Name ssh-agent | Set-Service -StartupType Manual
*     Start-Service ssh-agent

In a terminal window without elevated permissions, add your SSH private key to the ssh-agent. If you created your key with a different name, or if you are adding an existing key that has a different name, replace id_ed25519 in the command with the name of your private key file and YOU with the Computer User Account Name.
*     ssh-add c:/Users/YOU/.ssh/id_ed25519

## Adding a new SSH key to your account on GitHub.
Copy the SSH public key to your clipboard.
If your SSH public key file has a different name than the example code, modify the filename to match your current setup. When copying your key, don't add any newlines or whitespace.
 *     cat ~/.ssh/id_ed25519.pub | clip
In the upper-right corner of any page on GitHub, click your profile photo, then click Settings.

In the "Access" section of the sidebar, click SSH and GPG keys.

Click New SSH key or Add SSH key.

In the "Title" field, add a descriptive label for the new key. For example, if you're using a personal laptop, you might call this key "Personal laptop".

Select the type of key, either authentication or signing. For more information about commit signing, see About commit signature verification.

In the "Key" field, paste your public key.

Click Add SSH key.

If prompted, confirm access to your account on GitHub. For more information, see "Sudo mode."

# Cloning a Repository 
Open a Terminal Window

Change the current working directory to the location where you want the cloned directory.

Type git clone, and then paste the line below to clone the OCTAcquisiton repository.
*     git clone https://github.com/CarolineMagnain/OCTAcquisition.git
Press Enter to create your local clone.


# Steps to set Executable to run 
Locate the "windeployqt" directory:
This is typically found in the "bin" folder within your Qt installation directory (e.g., "C:\Qt\5.15.2\msvc2015_64\bin"). 

Access environment variables:

Open the Start menu and search for "environment variables". 

Select "Edit the system environment variables". 

Edit the "Path" variable:

In the "System variables" section, find "Path" and click "Edit". 

Click "New" and paste the full path to your Qt "bin" directory. 

CD to the executable directory created by your selected Qt Creator build kit. For example, from the repository root:
*     cd .\src\build\Desktop_Qt_5_15_2_MSVC2015_64bit-Debug\debug
Run the following command to copy over files for the exe file
*     windeployqt .\OCT.exe

The executable should now be able to run. A shortcut can also be added to the desktop for easy access. 
