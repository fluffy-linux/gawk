{
	# We use "&&" and not ";" so it works with Windows shells as well.
	cmd = "sleep 2 && cat - 1>&2 && sleep 2"
	print |& cmd; close(cmd, "to")
	fflush(cmd); system("sleep 4")
	print |& cmd; print ERRNO
}
# The child waits 2 s before it writes, and gawk 4 s before its last
# print (line 5), so that the output's order is the same every time:
# the fflush warning, the child's line, then the fatal error.  (Writing
# at once, the child raced gawk's warning, and a loaded machine printed
# its line first.)
