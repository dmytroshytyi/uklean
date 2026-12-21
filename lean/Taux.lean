-- Author : Dmytro Shytyi , date 21:12:2026
import Std

-- Une hausse et une remise de même taux positif diminuent le prix initial.
theorem tauxOpposes (x r : Rat) (hx : 0 < x) (hr : 0 < r) : x*(1+r)*(1-r) < x := by
  have sq := Rat.mul_pos hr hr
  have eq : (1+r)*(1-r) = 1 - r*r := by grind
  have lt : 1 - r*r < 1 := by grind
  rw [Rat.mul_assoc,eq]
  simpa only [Rat.mul_one] using Rat.mul_lt_mul_of_pos_left lt hx
