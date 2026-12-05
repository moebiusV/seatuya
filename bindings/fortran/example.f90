! example.f90 -- the Fortran binding, read-only: the device [sousvide] of
! seatuya.conf, its data points, and nothing written.
!
!   gfortran seatuya_ffi.f90 seatuya.f90 example.f90 -o example -lseatuya
!
! Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
program example
  use seatuya
  implicit none
  type(seatuya_device) :: d
  type(seatuya_dp), allocatable :: p(:)
  character(len=200) :: msg
  integer :: i, rc

  print "(a)", "seatuya " // seatuya_version()
  msg = ""
  call d%from_config("sousvide", stat=rc, errmsg=msg)
  if (rc == 0) call d%refresh(stat=rc, errmsg=msg)
  if (rc /= 0) then
    print "(a)", "example: " // trim(msg)
    error stop 1
  end if
  print "(a)", "device " // d%device_id() // " at " // d%host() // ", protocol " // d%protocol()
  p = d%dps()
  do i = 1, size(p)
    print "(a,i0,a)", "dp ", p(i)%id, " = " // text(p(i)%value)
  end do
  call d%close()
end program example
