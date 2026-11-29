
First, check where you are:

git status
git log --oneline --decorate -5
If your amended commit is the only local commit you want to discard
git reset --hard origin/master

If your repo's master isn't tracking origin/master, first check:

git branch -vv

Or, if your local master is the pristine baseline you want:

git checkout master
git reset --hard master

But be careful: reset --hard deletes uncommitted changes.

Then make your changes again
vim drivers/remoteproc/ti_k3_m4_remoteproc.c

Add your change, inspect it:

git diff

Then make a completely fresh commit:

git add drivers/remoteproc/ti_k3_m4_remoteproc.c

git commit -s -m "remoteproc: k3-m4: disable M4 auto boot"

Then generate the patch:

git format-patch -1 HEAD

And copy it into your Yocto layer:

cp 0001-remoteproc-k3-m4-disable-M4-auto-boot.patch \
    /home/blek/tisdk/sources/meta-spyros-am64b/recipes-kernel/linux/files/
One thing I'd do before resetting

If you're not 100% sure what branch/commit is the pristine TI master, run:

git log --oneline --decorate --graph -10

If you paste that output here, I can tell you exactly which git reset command to use so you don't accidentally nuke the wrong commit.