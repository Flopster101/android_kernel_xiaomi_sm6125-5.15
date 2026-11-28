// SPDX-License-Identifier: GPL-2.0-only
/*
 * scm_call2() over SMCCC: x1 is the arginfo, arguments start at x2,
 * a0 returns the status and a1..a3 the call results.
 */
#include <linux/arm-smccc.h>
#include <linux/errno.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <soc/qcom/scm.h>

int scm_call2(u32 cmd_id, struct scm_desc *desc)
{
	struct arm_smccc_res res;

	if (!desc)
		return -EINVAL;

	arm_smccc_smc(cmd_id, desc->arginfo,
		      desc->args[0], desc->args[1],
		      desc->args[2], desc->args[3],
		      desc->args[4], desc->args[5], &res);

	desc->ret[0] = res.a1;
	desc->ret[1] = res.a2;
	desc->ret[2] = res.a3;

	return (int)res.a0;
}
EXPORT_SYMBOL_GPL(scm_call2);

int scm_call2_atomic(u32 cmd_id, struct scm_desc *desc)
{
	return scm_call2(cmd_id, desc);
}
EXPORT_SYMBOL_GPL(scm_call2_atomic);

int scm_call2_noretry(u32 cmd_id, struct scm_desc *desc)
{
	return scm_call2(cmd_id, desc);
}
EXPORT_SYMBOL_GPL(scm_call2_noretry);
